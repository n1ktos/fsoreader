#include <aso/aso_cmd.h>
#include "fso.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef TOKEN_TYPE
#undef _TOKEN_TYPE
#define Compare(str1, str2) (!strcmp(str1, str2))

#define RUG ASO_RED ASO_UNDERLINE ASO_GLOW
#define PERR ASO_GLOW " [ PARSER ] "

typedef enum F_TOK_TYPE{
    TOKEN_EOF, TOKEN_INDENT, TOKEN_NUMBER, TOKEN_STRING, TOKEN_COLON, TOKEN_SEMI, TOKEN_LEFT_SQUARE, TOKEN_RIGHT_SQUARE, TOKEN_LEFT_BRACE, TOKEN_RIGHT_BRACE,TOKEN_EQ_SIGN, TOKEN_COMA, TOKEN_UNDEFINED
}F_TOK_TYPE;

typedef struct Tok{
    char *value;
    F_TOK_TYPE type;
}Tok;

typedef struct Ctx{
    char *file_name;
    unsigned int line, column;
}Ctx;

Tok next(char **src, Ctx *context);
int read_file(const char *fname, FSO_Field *output);
