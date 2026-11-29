// fso - kopia json do zapisywania danych w plikach
#include <aso/aso_cmd.h>
#include <unistd.h>
#include "fso.h"
int main(int argc, char **argv){
    if(argc <= 1) {
        printc(ASO_RED ASO_GLOW ASO_UNDERLINE "Nie podano pliku!\n");
        return 1;
    }
    if(access(argv[1], F_OK)){
        printc(ASO_RED ASO_GLOW "Plik \""ASO_RESET ASO_UNDERLINE ASO_RED"%s\""ASO_RED ASO_GLOW" nie istnieje!\n", argv[1]);
        return 1;
    }
    FSO_Field *fso = ParseFso(argv[1]);
    
    char *string = GetValue(fso, "field3");
    if(!string) { printf("nie znaleziono takiego pola\n"); return 1;}
    printf("field2: %s\n", string);
    double *f1 = GetValue(fso, "field1");
    if(!f1) { printf("nie znaleziono takiego pola\n"); return 1;}
    printf("field2: %lf", *f1);
    return 0;
}
