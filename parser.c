#include "parser.h"
char *parse_file(const char *fname);
int read_file(const char *fname, FSO_Field *output);
int build_tree(char *src, FSO_Field *output){
    Ctx ctx = {.column = 1, .line = 1};
    Tok tok;
    while((tok = next(&src, &ctx)).type != TOKEN_EOF){
        
    }
    return 0;
}
int read_file(const char *fname, FSO_Field *output){
    if(!fname || output) return 1;
    char *src = parse_file(fname);
    build_tree(src, output);
    free(src);
    return 0;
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
