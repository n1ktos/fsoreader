#include "fso.h"
#include <string.h>
#define Compare(str1, str2) (!strcmp(str1, str2))


typedef enum TOKEN_TYPE{
    TOKEN_EOF, TOKEN_INDENT, TOKEN_NUMBER, TOKEN_STRING, TOKEN_COLON, TOKEN_SEMI, TOKEN_LEFT_SQUARE, TOKEN_RIGHT_SQUARE, TOKEN_LEFT_BRACE, TOKEN_RIGHT_BRACE
}TOKEN_TYPE;

typedef struct Tok{
    char *value;
    TOKEN_TYPE type;
}Tok;
