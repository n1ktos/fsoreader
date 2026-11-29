#include <stdlib.h>
typedef struct FSO_Field FSO_Field;
typedef enum FSO_FIELD_TYPE {
    FSO_NUMBER, 
    FSO_STRING, 
    FSO_ARRAY,
    FSO_STRUCT
}FSO_FIELD_TYPE;
typedef struct FSO_Field {
    FSO_FIELD_TYPE type;
    void *value;
    int count;
    int dim;
}FSO_Field;
typedef struct FSO_List{
    char **list_of_names;
    FSO_Field *list_of_fields;
    size_t count;
    size_t capacity;
}FSO_List;
FSO_Field *GetField(FSO_Field *scope, char *name);
void *GetValue(FSO_Field *fso, char *name);
FSO_Field *CreateField(FSO_Field *fso, char *name, FSO_FIELD_TYPE type, void *value, ...);
int PutValue(FSO_Field *fso, char *name, void *value, FSO_FIELD_TYPE type);

FSO_Field *ParseFso(char *fname);
void FreeFso(FSO_Field *main_field);
