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
    (*number) += 1;
    // *number += 1;
    // char *name = formattext("field%d", (int)*number);
    // if(!name) return 1;
    // CreateField(root, name, FSO_NUMBER, number, 1, 1);
    // PutValue(root, "field1", number, FSO_NUMBER);
    SaveFso(root, "fsofiles/test2.fso");
    FreeFso(root);
    return 0;
}
