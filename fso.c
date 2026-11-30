#include "fso.h"
#include "parser.h"
#include <stdint.h>
#include <string.h>
#include <stdarg.h>

char *formattext(char *text, ...) {
    va_list args;
    va_start(args, text);

    va_list copy;
    va_copy(copy, args);

    int size = vsnprintf(NULL, 0, text, copy);
    va_end(copy);

    if(size < 0) {
        va_end(args);
        return NULL;
    }

    char *result = malloc(size + 1);
    if(!result) {
        va_end(args);
        return NULL;
    }

    vsnprintf(result, size + 1, text, args);
    va_end(args);

    return result;
}
static FSO_Field *find_field(FSO_Field *scope, const char *name, size_t length){
    if(!scope || scope->type != FSO_STRUCT || !scope->value) return NULL;
    FSO_Field *fields = scope->value;
    for(int i = 0; i < scope->count; i++){
        if(fields[i].name && strlen(fields[i].name) == length && !strncmp(fields[i].name, name, length)){
            return &fields[i];
        }
    }
    return NULL;
}

FSO_Field *GetField(FSO_Field *scope, char *name){
    if(!scope || !name || !*name) return NULL;
    FSO_Field *current = NULL;
    const char *cursor = name;
    while(*cursor){
        if(!current || *cursor == '.'){
            if(*cursor == '.') cursor++;
            if(!*cursor) return NULL;
            
            const char *start = cursor;
            while(*cursor && *cursor != '.' && *cursor != '[') cursor++;
            if(start == cursor) return NULL;
            current = find_field(current ? current : scope, start, (size_t)(cursor - start));
            if(!current) return NULL;
        }

        while(*cursor == '['){
            if(current->type != FSO_ARRAY || !current->value) return NULL;
            cursor++;
            if(*cursor < '0' || *cursor > '9') return NULL;
            size_t index = 0;
            while(*cursor >= '0' && *cursor <= '9'){
                size_t digit = (size_t)(*cursor - '0');
                if(index > (SIZE_MAX - digit) / 10) return NULL;
                index = index * 10 + digit;
                cursor++;
            }
            if(*cursor != ']') return NULL;
            cursor++;
            if(index >= (size_t)current->count) return NULL;
            current = &((FSO_Field *)current->value)[index];
        }

        if(*cursor && *cursor != '.') return NULL;
    }

    return current;
}
void *GetValue(FSO_Field *fso, char *name){
    FSO_Field *field = GetField(fso, name);
    return field ? field->value : NULL;
}

static void free_field_data(FSO_Field *field){
    if(!field) return;

    if(field->type == FSO_STRUCT || field->type == FSO_ARRAY){
        FSO_Field *fields = field->value;
        if(fields) for(int i = 0; i < field->count; i++) free_field_data(&fields[i]);
        if(fields) free(fields);
    }else{
        free(field->value);
    }

    field->value = NULL;
    field->count = 0;
    field->dim = 0;
}

static int copy_field_data(FSO_Field *dst, FSO_FIELD_TYPE type, const void *value, int count, int dim){
    if(!dst || count < 0 || dim < 0) return 1;

    dst->type = type;
    dst->count = count;
    dst->dim = dim;

    if(type == FSO_NUMBER){
        if(!value) return 1;

        dst->value = malloc(sizeof(double));
        if(!dst->value) return 1;

        memcpy(dst->value, value, sizeof(double));
        return 0;
    }

    if(type == FSO_STRING){
        if(!value) return 1;

        size_t size = strlen(value) + 1;
        dst->value = malloc(size);
        if(!dst->value) return 1;

        memcpy(dst->value, value, size);
        return 0;
    }

    if(type != FSO_STRUCT && type != FSO_ARRAY) return 1;

    if(!count) return 0;
    if(!value) return 1;
    if((size_t)count > SIZE_MAX / sizeof(FSO_Field)) return 1;

    FSO_Field *source = (FSO_Field *)value;
    FSO_Field *fields = calloc((size_t)count, sizeof(FSO_Field));
    if(!fields) return 1;

    dst->value = fields;

    for(int i = 0; i < count; i++){
        if(source[i].name){
            size_t size = strlen(source[i].name) + 1;
            fields[i].name = malloc(size);

            if(!fields[i].name) return 1;
            memcpy(fields[i].name, source[i].name, size);
        }

        if(copy_field_data(
            &fields[i],
            source[i].type,
            source[i].value,
            source[i].count,
            source[i].dim
        )) return 1;
    }

    return 0;
}

static void destroy_field(FSO_Field *field){
    if(!field) return;

    free(field->name);
    free_field_data(field);
    memset(field, 0, sizeof(*field));
}

FSO_Field *CreateField(FSO_Field *fso, char *name, FSO_FIELD_TYPE type, void *value, int count, int dim){
    if(!fso || fso->type != FSO_STRUCT || !name || !*name) return NULL;
    if(count < 0 || dim < 0) return NULL;

    if(find_field(fso, name, strlen(name))) return NULL;

    if(fso->count < 0 || (size_t)fso->count >= SIZE_MAX / sizeof(FSO_Field)) return NULL;

    FSO_Field field = {0};

    size_t name_size = strlen(name) + 1;
    field.name = malloc(name_size);
    if(!field.name) return NULL;

    memcpy(field.name, name, name_size);

    if(copy_field_data(&field, type, value, count, dim)){
        destroy_field(&field);
        return NULL;
    }

    FSO_Field *fields = realloc(
        fso->value,
        sizeof(FSO_Field) * (size_t)(fso->count + 1)
    );

    if(!fields){
        destroy_field(&field);
        return NULL;
    }

    fso->value = fields;
    fields[fso->count++] = field;

    return &fields[fso->count - 1];
}

int PutValue(FSO_Field *fso, char *name, void *value, FSO_FIELD_TYPE type){
    if(!fso || !name || !value) return 1;

    FSO_Field *field = GetField(fso, name);
    if(!field || field->type != type) return 1;

    FSO_Field temp = {0};

    if(copy_field_data(&temp, type, value, field->count, field->dim)){
        destroy_field(&temp);
        return 1;
    }

    free_field_data(field);

    field->value = temp.value;
    field->count = temp.count;
    field->dim = temp.dim;

    return 0;
}

int ChangeType(FSO_Field *fso, char *name, FSO_FIELD_TYPE type){
    if(!fso || !name) return 1;
    if(type < FSO_NUMBER || type > FSO_STRUCT) return 1;

    FSO_Field *field = GetField(fso, name);
    if(!field) return 1;

    void *value = NULL;

    if(type == FSO_NUMBER){
        value = calloc(1, sizeof(double));
        if(!value) return 1;
    }

    if(type == FSO_STRING){
        value = calloc(1, 1);
        if(!value) return 1;
    }

    free_field_data(field);

    field->type = type;
    field->value = value;
    field->count = type == FSO_NUMBER || type == FSO_STRING ? 1 : 0;
    field->dim = 1;

    return 0;
}



static char field_base_type(FSO_Field *field){
    if(!field) return 'n';

    if(field->type == FSO_NUMBER) return 'n';
    if(field->type == FSO_STRING) return 's';
    if(field->type == FSO_STRUCT) return 'f';

    if(field->type == FSO_ARRAY && field->count > 0 && field->value) return field_base_type((FSO_Field *)field->value);

    return 'n';
}

static int write_indent(FILE *file, int depth){
    for(int i = 0; i < depth; i++){
        if(fputs("    ", file) == EOF) return 1;
    }

    return 0;
}

static int write_string(FILE *file, const char *str){
    if(fputc('"', file) == EOF) return 1;

    for(const unsigned char *p = (const unsigned char *)str; *p; p++){
        switch(*p){
            case '"':
                if(fputs("\\\"", file) == EOF) return 1;
                break;

            case '\\':
                if(fputs("\\\\", file) == EOF) return 1;
                break;

            case '\n':
                if(fputs("\\n", file) == EOF) return 1;
                break;

            case '\r':
                if(fputs("\\r", file) == EOF) return 1;
                break;

            case '\t':
                if(fputs("\\t", file) == EOF) return 1;
                break;

            default:
                if(fputc(*p, file) == EOF) return 1;
                break;
        }
    }

    return fputc('"', file) == EOF;
}

static int write_fields(FILE *file, FSO_Field *fields, int count, int depth);

static int write_value(FILE *file, FSO_Field *field, int depth){
    if(!field) return 1;

    switch(field->type){
        case FSO_NUMBER:
            if(!field->value) return 1;
            return fprintf(file, "%.17g", *(double *)field->value) < 0;

        case FSO_STRING:
            if(!field->value) return 1;
            return write_string(file, field->value);

        case FSO_STRUCT:
            if(fputs("{\n", file) == EOF) return 1;

            if(write_fields(file, field->value, field->count, depth + 1)) return 1;

            if(write_indent(file, depth)) return 1;
            return fputc('}', file) == EOF;

        case FSO_ARRAY: {
            if(fputc('[', file) == EOF) return 1;

            FSO_Field *items = field->value;

            for(int i = 0; i < field->count; i++){
                if(i && fputs(", ", file) == EOF) return 1;

                if(write_value(file, &items[i], depth)) return 1;
            }

            return fputc(']', file) == EOF;
        }
    }

    return 1;
}

static int write_fields(FILE *file, FSO_Field *fields, int count, int depth){
    if(count < 0 || (count > 0 && !fields)) return 1;
    for(int i = 0; i < count; i++){
        FSO_Field *field = &fields[i];

        if(!field->name) return 1;

        if(write_indent(file, depth)) return 1;

        if(fprintf(file, "%s:", field->name) < 0) return 1;

        if(field->type == FSO_ARRAY){
            char base = field_base_type(field);

            for(int j = 0; j < field->dim; j++){
                if(fputc('l', file) == EOF) return 1;
            }

            if(fputc(base, file) == EOF) return 1;
        }else{
            char base = field_base_type(field);
            if(fputc(base, file) == EOF) return 1;
        }

        if(fputs(" = ", file) == EOF) return 1;

        if(write_value(file, field, depth)) return 1;

        if(fputs(";\n\n", file) == EOF) return 1;
    }

    return 0;
}

int SaveFso(FSO_Field *root, char *name){
    if(!root || !name || root->type != FSO_STRUCT) return 1;

    FILE *file = fopen(name, "w");
    if(!file) return 1;

    int result = write_fields(file, root->value, root->count, 0);

    if(fclose(file) != 0) result = 1;

    return result;
}
