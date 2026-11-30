#ifndef FSO_H
#define FSO_H

#include <stddef.h>

typedef struct FSO_Field FSO_Field;

typedef enum FSO_FIELD_TYPE {
    FSO_NUMBER,
    FSO_STRING,
    FSO_ARRAY,
    FSO_STRUCT
} FSO_FIELD_TYPE;

struct FSO_Field {
    char *name;
    FSO_FIELD_TYPE type;
    FSO_FIELD_TYPE element_type;
    void *value;

    size_t count;
    size_t dim;
    size_t *shape;
    size_t elements;

    void *view;
};

FSO_Field *CreateFso(const char *name);
FSO_Field *CreateField(FSO_Field *scope, const char *name, FSO_FIELD_TYPE type);

int PutValue(FSO_Field *field, const double *values, size_t count);
int FsoPushValue(FSO_Field *field, const double *values, size_t count);

FSO_Field *GetField(FSO_Field *scope, const char *name);
void *GetValue(FSO_Field *fso, const char *name);
size_t *GetCounts(FSO_Field *fso, const char *name);

void FSO_FreeField(FSO_Field *field);
void FreeFso(FSO_Field *root);

char *type_to_text(const FSO_Field *field);
int SaveFso(FSO_Field *root, const char *name);

#endif
