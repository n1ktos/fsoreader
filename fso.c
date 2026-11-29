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
    FSO_Field *fso = NULL;
    if(read_file(fname, fso)) return NULL;
    return fso;
}
void FreeFso(FSO_Field *main_field){
    return;
}
