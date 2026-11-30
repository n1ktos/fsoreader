// fso - kopia json do zapisywania danych w plikach
#include <aso/aso_cmd.h>
#include <unistd.h>
#include "fso.h"
#include "helper.h"
int main(int argc, char **argv){
    if(argc <= 1) {
        printc(ASO_RED ASO_GLOW ASO_UNDERLINE "Nie podano pliku!\n");
        return 1;
    }
    if(access(argv[1], F_OK)){
        printc(ASO_RED ASO_GLOW "Plik \""ASO_RESET ASO_UNDERLINE ASO_RED"%s\""ASO_RED ASO_GLOW" nie istnieje!\n", argv[1]);
        return 1;
    }
    FSO_Field *root = ParseFso(argv[1]);
    double *number = GetValue(root, "field1");
    if(!number) return 1;
    FSO_Field *list_field = GetField(root, "field2");
    if(!list_field){
        printf("NIE MA FIELD2");
        return 1;
    }
    double *list = GetValue(root, "field2");
    if(!list){
        printf("NIE MA LISTY");
        return 1;
    }
    for (int i = 0; i < list_field->count; i++) {
        printf("%lf ", list[i]);
    }
    
    SaveFso(root, "fsofiles/test2.fso");
    FreeFso(root);
    return 0;
}
