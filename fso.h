#include <stdlib.h>
typedef struct FSO_Field FSO_Field;
typedef enum FSO_FIELD_TYPE {
    FSO_NUMBER, 
    FSO_STRING, 
    FSO_ARRAY,
    FSO_STRUCT
}FSO_FIELD_TYPE;
typedef struct FSO_Field {
    char *name;
    FSO_FIELD_TYPE type;
    void *value;
    int count;
    int dim;
}FSO_Field;
FSO_Field *GetField(FSO_Field *scope, char *name);
void *GetValue(FSO_Field *fso, char *name);
FSO_Field *CreateField(FSO_Field *fso, char *name, FSO_FIELD_TYPE type, void *value, int count, int dim);
int PutValue(FSO_Field *fso, char *name, void *value, FSO_FIELD_TYPE type);

FSO_Field *ParseFso(char *fname);
void FreeFso(FSO_Field *main_field);

int ChangeType(FSO_Field *fso, char *name, FSO_FIELD_TYPE type);
int SaveFso(FSO_Field *root, char *name);
