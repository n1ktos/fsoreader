#include "parser.h"

static void advance(char **src, Ctx *context){
    if(**src == '\n'){
        context->line++;
        context->column = 1;
    }else context->column++;
    (*src)++;
}

static Tok token_from_range(F_TOK_TYPE type, const char *start, size_t length){
    Tok tok = {.type = type, .value = malloc(length + 1)};
    if(!tok.value){
        tok.type = TOKEN_UNDEFINED;
        fprintf(stderr, "Błąd pamięci podczas czytania pliku!\n");
        return tok;
    }
    memcpy(tok.value, start, length);
    tok.value[length] = '\0';
    return tok;
}

static bool decimal_syntax(const char *s){
    const char *p = s;
    bool has_digit = false;
    if(*p == '+' || *p == '-') p++;
    while(*p >= '0' && *p <= '9'){
        has_digit = true;
        p++;
    }
    if(*p == '.'){
        p++;
        while(*p >= '0' && *p <= '9'){
            has_digit = true;
            p++;
        }
    }
    if(!has_digit) return false;
    if(*p == 'e' || *p == 'E'){
        bool has_exponent_digit = false;
        p++;
        if(*p == '+' || *p == '-') p++;
        while(*p >= '0' && *p <= '9'){
            has_exponent_digit = true;
            p++;
        }
        if(!has_exponent_digit) return false;
    }

    return *p == '\0';
}

static bool parse_double(const char *s, double *out){
    if(!s || !out || !decimal_syntax(s)) return false;

    errno = 0;
    char *end = NULL;
    double value = strtod(s, &end);
    if(end == s || *end != '\0' || errno == ERANGE || !isfinite(value)){
        return false;
    }
    *out = value;
    return true;
}
void skipws(char **src, Ctx *context){
    if(!src || !*src || !context) return;
    while(1){
        while(**src && isspace((unsigned char)**src)) advance(src, context);
        if((*src)[0] == '/' && (*src)[1] == '/'){
            while(**src && **src != '\n') advance(src, context);
            continue;
        }
        break;
    }
}

static Tok indent(char **src, Ctx *context){
    char *start = *src;
    while(**src && (isalnum((unsigned char)**src) || **src == '_' || **src == '-'))advance(src, context);
    return token_from_range(TOKEN_INDENT, start, (size_t)(*src - start));
}

static bool number_char(char c){
    return (c >= '0' && c <= '9') ||
           (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           c == '_' || c == '.' || c == '+' || c == '-';
}

static Tok number(char **src, Ctx *context){
    char *start = *src;
    char *p = start;
    bool valid = true;
    bool has_digit = false;

    if(*p == '+' || *p == '-') p++;
    while(*p >= '0' && *p <= '9'){
        has_digit = true;
        p++;
    }
    if(*p == '.'){
        p++;
        while(*p >= '0' && *p <= '9'){
            has_digit = true;
            p++;
        }
    }

    if(!has_digit){
        valid = false;
    }else if(*p == 'e' || *p == 'E'){
        bool has_exponent_digit = false;
        p++;
        if(*p == '+' || *p == '-') p++;
        while(*p >= '0' && *p <= '9'){
            has_exponent_digit = true;
            p++;
        }
        if(!has_exponent_digit) valid = false;
    }

    if(number_char(*p)){
        valid = false;
        while(number_char(*p)) p++;
    }

    size_t length = (size_t)(p - start);
    Tok tok = token_from_range(valid ? TOKEN_NUMBER : TOKEN_UNDEFINED,
                               start, length);
    while(*src < p) advance(src, context);

    if(tok.type == TOKEN_NUMBER){
        double value;
        if(!parse_double(tok.value, &value)) tok.type = TOKEN_UNDEFINED;
    }
    return tok;
}
static Tok string(char **src, Ctx *context){
    char *start = *src;
    char *scan = start + 1;
    bool closed = false;

    while(*scan && *scan != '\n' && *scan != '\r'){
        if(*scan == '\\' && scan[1]) scan += 2;
        else if(*scan == '"'){
            closed = true;
            break;
        }else scan++;
    }
    size_t capacity = (size_t)(scan - (start + 1)) + 1;
    char *value = malloc(capacity);
    if(!value){
        fprintf(stderr, "Błąd pamięci podczas czytania pliku!\n");
        return (Tok){.type = TOKEN_UNDEFINED, .value = NULL};
    }
    advance(src, context);
    size_t length = 0;
    bool valid = closed;
    while(**src && **src != '\n' && **src != '\r' && **src != '"'){
        char ch = **src;
        advance(src, context);
        if(ch == '\\'){
            if(!**src || **src == '\n' || **src == '\r'){
                valid = false;
                break;
            }
            ch = **src;
            advance(src, context);
            switch(ch){
                case '"': value[length++] = '"'; break;
                case '\\': value[length++] = '\\'; break;
                case 'n': value[length++] = '\n'; break;
                case 'r': value[length++] = '\r'; break;
                case 't': value[length++] = '\t'; break;
                default: valid = false; break;
            }
        }else value[length++] = ch;
    }
    
    if(**src == '"') advance(src, context);
    else valid = false;
    
    value[length] = '\0';

    if(!valid){
        free(value);
        return (Tok){.type = TOKEN_UNDEFINED, .value = NULL};
    }
    return (Tok){.type = TOKEN_STRING, .value = value};
}

Tok next(char **src, Ctx *context){
    Tok tok = {.type = TOKEN_EOF, .value = NULL};
    if(!src || !*src || !context) return (Tok){.type = TOKEN_UNDEFINED, .value = NULL};
    skipws(src, context);
    if(**src == '\0') return tok;
    switch(**src){
        case ':': tok.type = TOKEN_COLON; break;
        case ';': tok.type = TOKEN_SEMI; break;
        case '=': tok.type = TOKEN_EQ_SIGN; break;
        case '{': tok.type = TOKEN_LEFT_BRACE; break;
        case '}': tok.type = TOKEN_RIGHT_BRACE; break;
        case '[': tok.type = TOKEN_LEFT_SQUARE; break;
        case ']': tok.type = TOKEN_RIGHT_SQUARE; break;
        case ',': tok.type = TOKEN_COMA; break;
        default: break;
    }

    if(tok.type != TOKEN_EOF){
        tok = token_from_range(tok.type, *src, 1);
        advance(src, context);
        return tok;
    }

    if(isalpha((unsigned char)**src) || **src == '_') return indent(src, context);
    if(
        isdigit((unsigned char)**src) || **src == '.' ||
        ((**src == '+' || **src == '-') &&
        ((*src)[1] == '.' || isdigit((unsigned char)(*src)[1])))
    ) return number(src, context);
    
    
    if(**src == '"') return string(src, context);

    tok = token_from_range(TOKEN_UNDEFINED, *src, 1);
    advance(src, context);
    return tok;
}
