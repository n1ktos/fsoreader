#include "parser.h"
typedef struct Parser {
    char *source;
    char *cursor;
    Ctx context;
    Tok token;
    bool failed;
} Parser;
static void free_field(FSO_Field *field) {
    FSO_FreeField(field);
}
static void token_clear(Tok *token){
    free(token->value);
    token->value = NULL;
}

static void parser_error(Parser *parser, const char *message, const char *expected){
    if(parser->failed) return;

    printc(
        " " ASO_BG_WHITE ASO_BLACK "[ FSO ]" ASO_RESET ASO_GLOW ASO_WHITE
        " %s:%u:%u: "
        ASO_RED "error: " ASO_RESET
        "%s",
        parser->context.file_name ? parser->context.file_name : "<plik>",
        parser->context.line,
        parser->context.column,
        message
    );

    if(expected){
        printc(" " ASO_MAGENTA ASO_UNDERLINE "%s" ASO_RESET, expected);
    }

    if(parser->token.value){
        printc(ASO_WHITE " (znaleziono " ASO_MAGENTA ASO_UNDERLINE "'%s'" ASO_WHITE ")", parser->token.value);
    }else if(parser->token.type == TOKEN_EOF){
        printc(ASO_WHITE " (koniec pliku)");
    }

    printc("\n");
    parser->failed = true;
}
static void parser_advance(Parser *parser){
    token_clear(&parser->token);
    parser->token = next(&parser->cursor, &parser->context);

    if(parser->token.type == TOKEN_UNDEFINED){
        parser_error(parser, "Niepoprawny token", NULL);
    }
}

static bool parser_expect(Parser *parser, F_TOK_TYPE type, const char *message, const char *expected){
    if(parser->failed) return false;
    if(parser->token.type != type){
        parser_error(parser, message, expected);
        return false;
    }
    return true;
}
static char *read_source(const char *filename){
    FILE *file = fopen(filename, "rb");
    if(!file){
        printc(ASO_BLUE "[ FSO ] " ASO_RED ASO_GLOW "ERROR " ASO_WHITE "Nie można otworzyć pliku " ASO_MAGENTA "'%s'\n", filename);
        return NULL;
    }

    if(fseek(file, 0, SEEK_END) != 0){
        fclose(file);
        printc(ASO_BLUE "[ FSO ] " ASO_RED ASO_GLOW "ERROR " ASO_WHITE "Nie można odczytać rozmiaru pliku " ASO_MAGENTA "'%s'\n", filename);
        return NULL;
    }

    long size = ftell(file);
    if(size < 0 || fseek(file, 0, SEEK_SET) != 0){
        fclose(file);
        printc(ASO_BLUE "[ FSO ] " ASO_RED ASO_GLOW "ERROR " ASO_WHITE "Nie można odczytać pliku " ASO_MAGENTA "'%s'\n", filename);
        return NULL;
    }

    char *source = malloc((size_t)size + 1);
    if(!source){
        fclose(file);
        printc(ASO_BLUE "[ FSO ] " ASO_RED ASO_GLOW "ERROR " ASO_WHITE "Brak pamięci podczas wczytywania " ASO_MAGENTA "'%s'\n", filename);
        return NULL;
    }

    size_t read_size = fread(source, 1, (size_t)size, file);
    if(read_size != (size_t)size && ferror(file)){
        free(source);
        fclose(file);
        printc(ASO_BLUE "[ FSO ] " ASO_RED ASO_GLOW "ERROR " ASO_WHITE "Błąd odczytu pliku " ASO_MAGENTA "'%s'\n", filename);
        return NULL;
    }

    source[read_size] = '\0';
    fclose(file);
    return source;
}

static bool append_field(FSO_Field *parent, FSO_Field field) {
    if(parent->count >= SIZE_MAX / sizeof(FSO_Field))
        return false;

    size_t new_count = parent->count + 1;

    FSO_Field *fields = realloc(
        parent->value,
        new_count * sizeof(*fields)
    );

    if(!fields) return false;

    parent->value = fields;
    fields[parent->count] = field;
    parent->count = new_count;

    return true;
}

static bool parse_fields(Parser *parser, FSO_Field *parent, F_TOK_TYPE terminator);

static bool parse_struct(Parser *parser, FSO_Field *field){
    if(!parser_expect(parser, TOKEN_LEFT_BRACE, "Oczekiwano", "'{'")) return false;

    parser_advance(parser);
    if(parser->failed) return false;

    field->type = FSO_STRUCT;
    field->dim = 1;

    if(!parse_fields(parser, field, TOKEN_RIGHT_BRACE)) return false;

    parser_advance(parser);
    return !parser->failed;
}
typedef struct NumericBuilder {
    double *data;
    size_t count;
    size_t capacity;
    size_t *shape;
    bool *shape_set;
    size_t dimensions;
} NumericBuilder;

static bool append_number(NumericBuilder *array, double value) {
    if(array->count == SIZE_MAX) return false;

    if(array->count == array->capacity) {
        size_t capacity = array->capacity ? array->capacity * 2 : 16;

        if(capacity < array->capacity || capacity > SIZE_MAX / sizeof(double))
            return false;

        double *data = realloc(array->data, capacity * sizeof(*data));

        if(!data) return false;

        array->data = data;
        array->capacity = capacity;
    }

    array->data[array->count++] = value;

    return true;
}

static bool parse_number_value(Parser *parser, double *result) {
    if(!parser_expect(parser, TOKEN_NUMBER, "Oczekiwano", "liczby"))
        return false;

    errno = 0;

    char *end = NULL;
    double value = strtod(parser->token.value, &end);

    if(end == parser->token.value || *end != '\0' ||
       errno == ERANGE || !isfinite(value)) {
        parser_error(parser, "Niepoprawna wartość liczbowa", NULL);
        return false;
    }

    *result = value;

    parser_advance(parser);

    return !parser->failed;
}

static bool parse_number_array_level(
    Parser *parser,
    NumericBuilder *array,
    size_t level
) {
    if(!parser_expect(parser, TOKEN_LEFT_SQUARE, "Oczekiwano", "'['"))
        return false;

    parser_advance(parser);

    if(parser->failed) return false;

    size_t count = 0;

    while(parser->token.type != TOKEN_RIGHT_SQUARE && !parser->failed) {
        if(level + 1 < array->dimensions) {
            if(!parse_number_array_level(parser, array, level + 1))
                return false;
        } else {
            double value;

            if(!parse_number_value(parser, &value))
                return false;

            if(!append_number(array, value)) {
                parser_error(parser, "Brak pamięci podczas budowania tablicy", NULL);
                return false;
            }
        }

        count++;

        if(parser->token.type == TOKEN_RIGHT_SQUARE) break;

        if(!parser_expect(parser, TOKEN_COMA, "Oczekiwano", "',' albo ']'"))
            return false;

        parser_advance(parser);

        if(parser->token.type == TOKEN_RIGHT_SQUARE) break;
    }

    if(!parser_expect(parser, TOKEN_RIGHT_SQUARE, "Oczekiwano", "']'"))
        return false;

    parser_advance(parser);

    if(parser->failed) return false;

    if(!array->shape_set[level]) {
        array->shape[level] = count;
        array->shape_set[level] = true;
    } else if(array->shape[level] != count) {
        parser_error(parser, "Tablica liczb musi być prostokątna", NULL);
        return false;
    }

    return true;
}

static bool parse_number_array(
    Parser *parser,
    FSO_Field *field,
    unsigned int dimensions
) {
    NumericBuilder array = {
        .dimensions = dimensions
    };

    array.shape = calloc(dimensions, sizeof(*array.shape));
    array.shape_set = calloc(dimensions, sizeof(*array.shape_set));

    if(!array.shape || !array.shape_set) {
        free(array.shape);
        free(array.shape_set);
        parser_error(parser, "Brak pamięci podczas budowania tablicy", NULL);
        return false;
    }

    if(!parse_number_array_level(parser, &array, 0)) {
        free(array.data);
        free(array.shape);
        free(array.shape_set);
        return false;
    }

    field->type = FSO_ARRAY;
    field->element_type = FSO_NUMBER;
    field->value = array.data;
    field->count = array.shape[0];
    field->dim = dimensions;
    field->shape = array.shape;
    field->elements = array.count;
    field->view = NULL;

    free(array.shape_set);

    return true;
}
static bool parse_number(Parser *parser, FSO_Field *field) {
    double value;

    if(!parse_number_value(parser, &value))
        return false;

    double *number = malloc(sizeof(*number));

    if(!number) {
        parser_error(parser, "Brak pamięci", NULL);
        return false;
    }

    *number = value;

    field->type = FSO_NUMBER;
    field->value = number;
    field->count = 1;
    field->dim = 0;

    return true;
}

static bool parse_string(Parser *parser, FSO_Field *field){
    if(!parser_expect(parser, TOKEN_STRING, "Oczekiwano", "tekstu w cudzysłowie")) return false;

    field->type = FSO_STRING;
    field->value = parser->token.value;
    field->count = 1;
    field->dim = 1;
    parser->token.value = NULL;

    parser_advance(parser);
    return !parser->failed;
}

static bool parse_value(Parser *parser, FSO_Field *field, unsigned int dimensions, char base_type);

static bool parse_array(Parser *parser, FSO_Field *field, unsigned int dimensions, char base_type) {
    if(base_type == 'n') return parse_number_array(parser, field, dimensions);

    if(!parser_expect(parser, TOKEN_LEFT_SQUARE, "Oczekiwano", "'['"))
        return false;

    field->type = FSO_ARRAY;
    field->element_type = base_type == 's' ? FSO_STRING : FSO_STRUCT;
    field->dim = dimensions;

    parser_advance(parser);

    if(parser->failed) return false;

    if(parser->token.type == TOKEN_RIGHT_SQUARE) {
        parser_advance(parser);
        return !parser->failed;
    }

    while(!parser->failed) {
        FSO_Field item = {0};

        if(!parse_value(parser, &item, dimensions - 1, base_type)) {
            free_field(&item);
            return false;
        }

        if(!append_field(field, item)) {
            free_field(&item);
            parser_error(parser, "Brak pamięci podczas powiększania tablicy", NULL);
            return false;
        }

        if(parser->token.type == TOKEN_RIGHT_SQUARE) break;

        if(!parser_expect(parser, TOKEN_COMA, "Oczekiwano", "',' albo ']'"))
            return false;

        parser_advance(parser);

        if(parser->token.type == TOKEN_RIGHT_SQUARE) break;
    }

    if(!parser_expect(parser, TOKEN_RIGHT_SQUARE, "Oczekiwano", "']'"))
        return false;

    parser_advance(parser);

    return !parser->failed;
}

static bool parse_value(Parser *parser, FSO_Field *field, unsigned int dimensions, char base_type){
    if(dimensions > 0) return parse_array(parser, field, dimensions, base_type);

    switch(base_type){
        case 'n': return parse_number(parser, field);
        case 's': return parse_string(parser, field);
        case 'f': return parse_struct(parser, field);
        default:
            parser_error(parser, "Nieznany typ wartości", NULL);
            return false;
    }
}

static bool parse_field(Parser *parser, FSO_Field *field){
    if(!parser_expect(parser, TOKEN_INDENT, "Oczekiwano", "nazwy pola")) return false;

    field->name = parser->token.value;
    parser->token.value = NULL;
    parser_advance(parser);
    if(parser->failed) return false;

    if(!parser_expect(parser, TOKEN_COLON, "Oczekiwano", "':' po nazwie pola")) return false;
    parser_advance(parser);

    if(!parser_expect(parser, TOKEN_INDENT, "Oczekiwano", "typu pola")) return false;

    char *type = parser->token.value;
    parser->token.value = NULL;
    parser_advance(parser);
    if(parser->failed){
        free(type);
        return false;
    }

    if(!parser_expect(parser, TOKEN_EQ_SIGN, "Oczekiwano", "'=' po typie pola")){
        free(type);
        return false;
    }
    parser_advance(parser);

    size_t length = strlen(type);
    size_t dimensions = 0;

    while(type[dimensions] == 'l') dimensions++;

    if(dimensions >= length || length - dimensions != 1 ||
       (type[dimensions] != 'n' && type[dimensions] != 's' && type[dimensions] != 'f')){
        free(type);
        parser_error(parser, "Nieznany typ pola (dozwolone typy bazowe: n, s, f; przedrostek l oznacza tablicę)", NULL);
        return false;
    }

    bool ok = parse_value(parser, field, (unsigned int)dimensions, type[dimensions]);
    free(type);

    if(!ok || parser->failed) return false;

    if(!parser_expect(parser, TOKEN_SEMI, "Oczekiwano", "';' na końcu pola")) return false;
    parser_advance(parser);
    return !parser->failed;
}

static bool parse_fields(Parser *parser, FSO_Field *parent, F_TOK_TYPE terminator){
    while(!parser->failed && parser->token.type != terminator){
        if(parser->token.type == TOKEN_EOF){
            parser_error(
                parser,
                terminator == TOKEN_EOF ? "Nieoczekiwany koniec pliku;" : "Nieoczekiwany koniec pliku; brakuje",
                terminator == TOKEN_EOF ? NULL : "'}'"
            );
            return false;
        }

        FSO_Field field = {0};
        if(!parse_field(parser, &field)){
            free_field(&field);
            return false;
        }

        if(!append_field(parent, field)){
            free_field(&field);
            parser_error(parser, "Brak pamięci podczas dodawania pola", NULL);
            return false;
        }
    }

    return !parser->failed;
}

int read_file(const char *fname, FSO_Field *output){
    if(!fname || !output) return 1;

    char *source = read_source(fname);
    if(!source) return 1;

    size_t filename_size = strlen(fname) + 1;
    char *filename = malloc(filename_size);
    if(!filename){
        free(source);
        return 1;
    }
    memcpy(filename, fname, filename_size);

    memset(output, 0, sizeof(*output));
    output->type = FSO_STRUCT;
    output->dim = 1;

    Parser parser = {
        .source = source,
        .cursor = source,
        .context = {
            .file_name = filename,
            .line = 1,
            .column = 1
        },
        .token = {0},
        .failed = false
    };

    parser.token = next(&parser.cursor, &parser.context);
    if(parser.token.type == TOKEN_UNDEFINED){
        parser_error(&parser, "Niepoprawny token", NULL);
    }

    bool ok = parse_fields(&parser, output, TOKEN_EOF);

    token_clear(&parser.token);
    free(parser.context.file_name);
    free(source);

    if(!ok || parser.failed) {
        FSO_FreeField(output);
        return 1;
    }

    return 0;
}

FSO_Field *ParseFso(char *fname){
    if(!fname) return NULL;

    FSO_Field *root = calloc(1, sizeof(*root));
    if(!root) return NULL;

    if(read_file(fname, root)){
        free(root);
        return NULL;
    }

    return root;
}
