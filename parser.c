#include "parser.h"
#define REERR ASO_RESET ASO_RED
#define SERR ASO_MAGENTA " [ SYNTAX ] " REERR
#define LINE ASO_WHITE ASO_GLOW "%s:%d:%d " REERR
#define UNDER ASO_UNDERLINE ASO_MAGENTA ASO_GLOW
#define LINEARG ctx->file_name, ctx->line, ctx->column

#define CLEAR free(tok.value)
#define CLEARNEXT do{CLEAR; tok = next(src, ctx);}while(0)

#define CHECK(_type, name) if(tok.type != _type){ printc(SERR LINE "Spodziewany " UNDER "'" name "'" REERR "! Znaleziono "UNDER"'%s'\n", LINEARG, tok.value);CLEAR;return 1;}
char *parse_file(const char *fname);
int read_file(const char *fname, FSO_Field *output);

int build_tree(char **src, FSO_Field *parent, Ctx *ctx){
    Tok tok;
    while(1){
        CHECK(TOKEN_INDENT, "Identyfikator");
        CLEARNEXT;
        CHECK(TOKEN_COLON, ":");
        CLEARNEXT;
        CHECK(TOKEN_INDENT, "Typ");
        CLEARNEXT;
        CHECK(TOKEN_EQ_SIGN, "=");
        CLEARNEXT;
        
        // if(tok.type != TOKEN_INDENT){
        //     printc(SERR LINE "Spodziewany " UNDER "'Identyfikator'" REERR "! Znaleziono "UNDER"'%s'\n", LINEARG, tok.value);
        //     CLEAR;
        //     return 1;
        // }
        
    }
    return 0;
}
int read_file(const char *fname, FSO_Field *output){
    if(!fname || output) return 1;
    char *src = parse_file(fname);
    char *cp = src;
    Ctx ctx = {.column = 1, .line = 1, .file_name = strdup(fname)};
    output = malloc(sizeof(FSO_Field));
    if(!output) {
        ASOERR("MEM", "Błąd pamięci!");
        return 1;
    };
    output->count = 0;
    output->dim = 1;
    output->name = NULL;
    int er = build_tree(&cp, output, &ctx);
    free(src);
    return er;
}
char *parse_file(const char *fname){
    char *result;
    long numbytes;
    FILE *file = fopen(fname, "r");
    if(!file){
        printc(PERR RUG "Otworzenie pliku zakończone niepowodzeniem!");
        return NULL;
    }
    fseek(file, 0L, SEEK_END);
    numbytes = ftell(file);

    fseek(file, 0L, SEEK_SET);

    result = calloc(numbytes, sizeof(char));
    if(!result){
        printc(PERR RUG "Błąd pamięci przy wczytywaniu zawartości pliku!");
        return NULL;
    }
    fread(result, sizeof(char), numbytes, file);
    fclose(file);
    return result;
}
