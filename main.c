// fso - kopia json do zapisywania danych w plikach
#include <aso/aso_cmd.h>
#define NOB_IMPLEMENTATION
#include <nob.h>
#include <unistd.h>
#include "fso.h"
int main(int argc, char **argv){
    // NOB AUTO RECOMPILATION
    NOB_GO_REBUILD_URSELF(argc, argv);
    Nob_Cmd cmd = {0};
    nob_cmd_append(&cmd, "gcc");
    nob_cmd_append(&cmd, "main.c", "fso.c", "parser.c");
    nob_cmd_append(&cmd, "-o", "program.exe");
    if (!nob_cmd_run_sync(cmd)) return 1;
    // END OF NOB
    if(argc <= 1) {
        printc(ASO_RED ASO_GLOW ASO_UNDERLINE "Nie podano pliku!");
        return 1;
    }
    if(access(argv[1], F_OK)){
        printc(ASO_RED ASO_GLOW "Plik \""ASO_RESET ASO_UNDERLINE ASO_RED"%s\""ASO_RED ASO_GLOW" nie istnieje!", argv[1]);
        return 1;
    }
    FSO_Field *fso = ParseFso(argv[1]);
    
    char *string = GetValue(fso, "field2");
    if(!string) {
        printf("nie znaleziono takiego pola");
        return 1;
    }
    printf("field2: %s", string);
    // FSO_Field f = {0};
    // f.count = 1;
    // f.value = malloc(sizeof(int) * 10);
    // int *arr = f.value;
    // arr[0] = 18;
    // arr[1] = 123;
    // printf("value 0: %d\nvalue 1: %d", *(int *)(f.value), *((int *)(f.value) + 1));
    
    // FSO file = ParseFile(argv[1]);
    // FSO_Field *field_1 = GetField(&file, "field_1");
    // int *f1val = GetValue(&file, "field_1");
    
    // // CreateField(FSO fso, char *name, FSO_FIELD_TYPE type, void *value, ...);
    // int val = 9;
    // FSO_Field *field_3 = CreateField(file, "field_3", FSO_NUMBER, &val);
    
    return 0;
}
