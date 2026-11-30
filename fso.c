#include "fso.h"
#include "parser.h"
#include <stdint.h>
#include <string.h>
#include <stdarg.h>

char *formattext(char *text, ...) {
    va_list args;
    va_start(args, text);

    va_list copy;
    va_copy(copy, args);

    int size = vsnprintf(NULL, 0, text, copy);
    va_end(copy);

    if(size < 0) {
        va_end(args);
        return NULL;
    }

    char *result = malloc(size + 1);
    if(!result) {
        va_end(args);
        return NULL;
    }

    vsnprintf(result, size + 1, text, args);
    va_end(args);

    return result;
}
static FSO_Field *find_field(FSO_Field *scope, const char *name, size_t length){
    if(!scope || scope->type != FSO_STRUCT || !scope->value) return NULL;
    FSO_Field *fields = scope->value;
    for(int i = 0; i < scope->count; i++){
        if(fields[i].name && strlen(fields[i].name) == length && !strncmp(fields[i].name, name, length)){
            return &fields[i];
        }
    }
    return NULL;
}

FSO_Field *GetField(FSO_Field *scope, char *name){
    if(!scope || !name || !*name) return NULL;
    FSO_Field *current = NULL;
    const char *cursor = name;
    while(*cursor){
        if(!current || *cursor == '.'){
            if(*cursor == '.') cursor++;
            if(!*cursor) return NULL;
            
            const char *start = cursor;
            while(*cursor && *cursor != '.' && *cursor != '[') cursor++;
            if(start == cursor) return NULL;
            current = find_field(current ? current : scope, start, (size_t)(cursor - start));
            if(!current) return NULL;
        }

        while(*cursor == '['){
            if(current->type != FSO_ARRAY || !current->value) return NULL;
            cursor++;
            if(*cursor < '0' || *cursor > '9') return NULL;
            size_t index = 0;
            while(*cursor >= '0' && *cursor <= '9'){
                size_t digit = (size_t)(*cursor - '0');
                if(index > (SIZE_MAX - digit) / 10) return NULL;
                index = index * 10 + digit;
                cursor++;
            }
            if(*cursor != ']') return NULL;
            cursor++;
            if(index >= (size_t)current->count) return NULL;
            current = &((FSO_Field *)current->value)[index];
        }

        if(*cursor && *cursor != '.') return NULL;
    }

    return current;
}
void *GetValue(FSO_Field *fso, char *name){
    return GetField(fso, name)->value;
}
FSO_Field *CreateField(FSO_Field *fso, char *name, FSO_FIELD_TYPE type, void *value, int count, int dim){
    return NULL;
}
int PutValue(FSO_Field *fso, char *name, void *value, FSO_FIELD_TYPE type){
    return 0;
}

char *type_to_text(FSO_FIELD_TYPE type, unsigned int dims){
    
}

char *convert_to_string(FSO_Field *fso){
    char *result = formattext("%s:%s = ", fso->name, type_to_text(fso->type, fso->dim));
    if(!result) return NULL;
    
    return result;
}

int SaveFso(FSO_Field *root, char *name){
    if(!root || !name) return 1;
    
    return 0;
}
