#include "fso.h"
#include <string.h>
#define Compare(str1, str2) (!strcmp(str1, str2))
FSO_Field *GetField(FSO_Field *scope, char *name);
void *GetValue(FSO_Field *fso, char *name);
FSO_Field *CreateField(FSO_Field *fso, char *name, FSO_FIELD_TYPE type, void *value, ...);
int PutValue(FSO_Field *fso, char *name, void *value, FSO_FIELD_TYPE type);

FSO_Field *ParseFso(char *fname);
void FreeFso(FSO_Field *main_field);
