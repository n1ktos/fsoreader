#include "fso.h"
#include "parser.h"
FSO_Field *GetField(FSO_Field *scope, char *name){
    return NULL;
}
void *GetValue(FSO_Field *fso, char *name){
    return NULL;
}
FSO_Field *CreateField(FSO_Field *fso, char *name, FSO_FIELD_TYPE type, void *value, ...){
    return NULL;
}
int PutValue(FSO_Field *fso, char *name, void *value, FSO_FIELD_TYPE type){
    return 0;
}

FSO_Field *ParseFso(char *fname){
    FSO_Field *result = NULL;
    ASOSUCCESS("parsing fso");
    if(read_file(fname, result)){
        return NULL;
    };
    ASOSUCCESS("DONE: parsing fso");
    return result;
}
void FreeFso(FSO_Field *main_field){
    return;
}
