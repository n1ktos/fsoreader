#include "fso.h"
#include <string.h>
#define Compare(str1, str2) (!strcmp(str1, str2))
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
    return NULL;
}
void FreeFso(FSO_Field *main_field){
    return;
}
