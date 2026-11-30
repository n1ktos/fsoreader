#include "helper.h"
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
