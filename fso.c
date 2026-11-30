#include "fso.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

static bool multiply_size(size_t a, size_t b, size_t *result) {
    if(b && a > SIZE_MAX / b) return false;

    *result = a * b;
    return true;
}
static void *build_numeric_view(FSO_Field *field) {
    if(!field || field->type != FSO_ARRAY ||
       field->element_type != FSO_NUMBER || !field->value)
        return NULL;

    if(field->dim == 1) return field->value;
    if(field->view) return field->view;

    size_t total = 0;
    size_t prefix = 1;

    for(size_t i = 0; i < field->dim - 1; i++) {
        if(!multiply_size(prefix, field->shape[i], &prefix))
            return NULL;

        if(total > SIZE_MAX - prefix) return NULL;

        total += prefix;
    }

    if(!total || total > SIZE_MAX / sizeof(void *)) return NULL;

    void **table = malloc(total * sizeof(*table));

    if(!table) return NULL;

    double *data = field->value;
    size_t offset = 0;
    prefix = 1;

    for(size_t level = 0; level < field->dim - 1; level++) {
        size_t current_count;

        if(!multiply_size(prefix, field->shape[level], &current_count)) {
            free(table);
            return NULL;
        }

        size_t next_offset = offset + current_count;

        for(size_t i = 0; i < current_count; i++) {
            if(level == field->dim - 2) {
                size_t data_offset;

                if(!multiply_size(i, field->shape[field->dim - 1], &data_offset)) {
                    free(table);
                    return NULL;
                }

                table[offset + i] = data + data_offset;
            } else {
                size_t child_offset;

                if(!multiply_size(i, field->shape[level + 1], &child_offset)) {
                    free(table);
                    return NULL;
                }

                table[offset + i] = &table[next_offset + child_offset];
            }
        }

        offset = next_offset;
        prefix = current_count;
    }

    field->view = table;

    return table;
}

static FSO_Field *numeric_path(FSO_Field *root, const char *name, const char **cursor) {
    const char *bracket = strchr(name, '[');

    if(!bracket) return NULL;

    size_t length = (size_t)(bracket - name);
    char *prefix = malloc(length + 1);

    if(!prefix) return NULL;

    memcpy(prefix, name, length);
    prefix[length] = '\0';

    FSO_Field *field = GetField(root, prefix);

    free(prefix);

    if(!field || field->type != FSO_ARRAY ||
       field->element_type != FSO_NUMBER)
        return NULL;

    *cursor = bracket;

    return field;
}
static bool resolve_numeric_indices(
    FSO_Field *field,
    const char *cursor,
    size_t *consumed,
    size_t *offset,
    size_t *prefix_index
) {
    *consumed = 0;
    *offset = 0;
    *prefix_index = 0;

    while(*cursor) {
        if(*consumed >= field->dim) return false;

        size_t index;

        if(!parse_index(&cursor, &index)) return false;
        if(index >= field->shape[*consumed]) return false;

        size_t stride = 1;

        for(size_t i = *consumed + 1; i < field->dim; i++) {
            if(!multiply_size(stride, field->shape[i], &stride))
                return false;
        }

        size_t contribution;

        if(!multiply_size(index, stride, &contribution))
            return false;

        if(*offset > SIZE_MAX - contribution)
            return false;

        *offset += contribution;

        if(!multiply_size(*prefix_index, field->shape[*consumed], prefix_index))
            return false;

        if(*prefix_index > SIZE_MAX - index)
            return false;

        *prefix_index += index;
        (*consumed)++;
    }

    return true;
}
FSO_Field *CreateFso(const char *name) {
    FSO_Field *root = calloc(1, sizeof(*root));

    if(!root) return NULL;

    root->type = FSO_STRUCT;
    root->name = strdup(name);

    if(name && !root->name) {
        free(root);
        return NULL;
    }

    return root;
}
void FSO_FreeField(FSO_Field *field) {
    if(!field) return;

    free(field->name);

    if(field->type == FSO_STRUCT ||
       (field->type == FSO_ARRAY && field->element_type != FSO_NUMBER)) {
        FSO_Field *items = field->value;

        for(size_t i = 0; items && i < field->count; i++)
            FSO_FreeField(&items[i]);

        free(items);
    } else {
        free(field->value);
    }

    free(field->shape);
    free(field->view);

    memset(field, 0, sizeof(*field));
}
void FreeFso(FSO_Field *root) {
    if(!root) return;

    FSO_FreeField(root);
    free(root);
}
static FSO_Field *find_field(FSO_Field *scope, const char *name, size_t length) {
    if(!scope || scope->type != FSO_STRUCT || !scope->value) return NULL;

    FSO_Field *fields = scope->value;

    for(size_t i = 0; i < scope->count; i++) {
        if(fields[i].name &&
           strlen(fields[i].name) == length &&
           !strncmp(fields[i].name, name, length))
            return &fields[i];
    }

    return NULL;
}
static bool parse_index(const char **cursor, size_t *index) {
    if(**cursor != '[') return false;

    (*cursor)++;

    if(**cursor < '0' || **cursor > '9') return false;

    size_t result = 0;

    while(**cursor >= '0' && **cursor <= '9') {
        size_t digit = (size_t)(**cursor - '0');

        if(result > (SIZE_MAX - digit) / 10) return false;

        result = result * 10 + digit;
        (*cursor)++;
    }

    if(**cursor != ']') return false;

    (*cursor)++;
    *index = result;

    return true;
}
FSO_Field *GetField(FSO_Field *scope, const char *name) {
    if(!scope || !name || !*name) return NULL;

    FSO_Field *current = scope;
    const char *cursor = name;

    while(*cursor) {
        const char *start = cursor;

        while(*cursor && *cursor != '.' && *cursor != '[')
            cursor++;

        if(start == cursor) return NULL;

        current = find_field(current, start, (size_t)(cursor - start));

        if(!current) return NULL;

        while(*cursor == '[') {
            size_t index;

            if(current->type != FSO_ARRAY ||
               current->element_type == FSO_NUMBER ||
               !current->value)
                return NULL;

            if(!parse_index(&cursor, &index)) return NULL;
            if(index >= current->count) return NULL;

            current = &((FSO_Field *)current->value)[index];
        }

        if(*cursor == '.') {
            cursor++;
            if(!*cursor) return NULL;
        } else if(*cursor) {
            return NULL;
        }
    }

    return current;
}
size_t *GetCounts(FSO_Field *fso, const char *name) {
    if(!fso || !name || !*name) return NULL;

    FSO_Field *field;
    const char *cursor = strchr(name, '[');

    if(!cursor) {
        field = GetField(fso, name);

        if(!field || field->type != FSO_ARRAY ||
           field->element_type != FSO_NUMBER)
            return NULL;

        return field->shape;
    }

    field = numeric_path(fso, name, &cursor);

    if(!field) return NULL;

    size_t consumed, offset, prefix_index;

    if(!resolve_numeric_indices(field, cursor, &consumed, &offset, &prefix_index))
        return NULL;

    if(consumed >= field->dim) return NULL;

    return field->shape + consumed;
}
void *GetValue(FSO_Field *fso, const char *name) {
    if(!fso || !name || !*name) return NULL;

    FSO_Field *field = GetField(fso, name);

    if(field) {
        if(field->type == FSO_ARRAY &&
           field->element_type == FSO_NUMBER)
            return build_numeric_view(field);

        return field->value;
    }

    const char *cursor;
    field = numeric_path(fso, name, &cursor);

    if(!field) return NULL;

    size_t consumed, offset, prefix_index;

    if(!resolve_numeric_indices(field, cursor, &consumed, &offset, &prefix_index))
        return NULL;

    if(!consumed) return build_numeric_view(field);

    double *data = field->value;

    if(!data) return NULL;

    if(consumed >= field->dim - 1)
        return data + offset;

    void **table = build_numeric_view(field);

    if(!table) return NULL;

    size_t table_offset = 0;
    size_t prefix = 1;

    for(size_t i = 0; i < consumed; i++) {
        if(!multiply_size(prefix, field->shape[i], &prefix))
            return NULL;

        if(table_offset > SIZE_MAX - prefix)
            return NULL;

        table_offset += prefix;
    }

    return table[table_offset + prefix_index];
}

static void free_field_data(FSO_Field *field){
    if(!field) return;

    if(field->type == FSO_STRUCT || field->type == FSO_ARRAY){
        FSO_Field *fields = field->value;
        if(fields) for(int i = 0; i < field->count; i++) free_field_data(&fields[i]);
        if(fields) free(fields);
    }else{
        free(field->value);
    }

    field->value = NULL;
    field->count = 0;
    field->dim = 0;
}

static int copy_field_data(FSO_Field *dst, FSO_FIELD_TYPE type, const void *value, int count, int dim){
    if(!dst || count < 0 || dim < 0) return 1;

    dst->type = type;
    dst->count = count;
    dst->dim = dim;

    if(type == FSO_NUMBER){
        if(!value) return 1;

        dst->value = malloc(sizeof(double));
        if(!dst->value) return 1;

        memcpy(dst->value, value, sizeof(double));
        return 0;
    }

    if(type == FSO_STRING){
        if(!value) return 1;

        size_t size = strlen(value) + 1;
        dst->value = malloc(size);
        if(!dst->value) return 1;

        memcpy(dst->value, value, size);
        return 0;
    }

    if(type != FSO_STRUCT && type != FSO_ARRAY) return 1;

    if(!count) return 0;
    if(!value) return 1;
    if((size_t)count > SIZE_MAX / sizeof(FSO_Field)) return 1;

    FSO_Field *source = (FSO_Field *)value;
    FSO_Field *fields = calloc((size_t)count, sizeof(FSO_Field));
    if(!fields) return 1;

    dst->value = fields;

    for(int i = 0; i < count; i++){
        if(source[i].name){
            size_t size = strlen(source[i].name) + 1;
            fields[i].name = malloc(size);

            if(!fields[i].name) return 1;
            memcpy(fields[i].name, source[i].name, size);
        }

        if(copy_field_data(
            &fields[i],
            source[i].type,
            source[i].value,
            source[i].count,
            source[i].dim
        )) return 1;
    }

    return 0;
}

static void destroy_field(FSO_Field *field){
    if(!field) return;

    free(field->name);
    free_field_data(field);
    memset(field, 0, sizeof(*field));
}

FSO_Field *CreateField(FSO_Field *scope, const char *name, FSO_FIELD_TYPE type) {
    if(!scope || scope->type != FSO_STRUCT || !name || !*name) return NULL;
    if(type == FSO_ARRAY) return NULL;
    if(scope->count >= SIZE_MAX / sizeof(FSO_Field)) return NULL;

    char *field_name = copy_text(name);

    if(!field_name) return NULL;

    size_t new_count = scope->count + 1;
    FSO_Field *fields = realloc(scope->value, new_count * sizeof(*fields));

    if(!fields) {
        free(field_name);
        return NULL;
    }

    scope->value = fields;

    FSO_Field *field = &fields[scope->count++];
    *field = (FSO_Field){
        .name = field_name,
        .type = type
    };

    return field;
}

int PutValue(FSO_Field *field, const double *values, size_t count) {
    if(!field || (count && !values)) return 1;

    if(field->type != FSO_NUMBER &&
       !(field->type == FSO_ARRAY && field->element_type == FSO_NUMBER))
        return 1;

    if(count > SIZE_MAX / sizeof(double)) return 1;

    double *data = NULL;
    size_t *shape = malloc(sizeof(*shape));

    if(!shape) return 1;

    if(count) {
        data = malloc(count * sizeof(*data));

        if(!data) {
            free(shape);
            return 1;
        }

        memcpy(data, values, count * sizeof(*data));
    }

    *shape = count;

    free(field->value);
    free(field->shape);
    free(field->view);

    field->type = FSO_ARRAY;
    field->element_type = FSO_NUMBER;
    field->value = data;
    field->count = count;
    field->dim = 1;
    field->shape = shape;
    field->elements = count;
    field->view = NULL;

    return 0;
}
int FsoPushValue(FSO_Field *field, const double *values, size_t count) {
    if(!field || field->type != FSO_ARRAY ||
       field->element_type != FSO_NUMBER || !field->shape)
        return 1;

    if(count && !values) return 1;

    size_t slice = 1;

    if(field->dim == 1) {
        slice = field->shape[0];
    } else {
        for(size_t i = 1; i < field->dim; i++) {
            if(!multiply_size(slice, field->shape[i], &slice))
                return 1;
        }
    }

    if(count != slice) return 1;
    if(field->elements > SIZE_MAX - count) return 1;

    size_t new_elements = field->elements + count;

    if(new_elements > SIZE_MAX / sizeof(double)) return 1;

    size_t new_dim = field->dim == 1 ? 2 : field->dim;
    size_t *new_shape = malloc(new_dim * sizeof(*new_shape));

    if(!new_shape) return 1;

    if(field->dim == 1) {
        new_shape[0] = 2;
        new_shape[1] = count;
    } else {
        memcpy(new_shape, field->shape, field->dim * sizeof(*new_shape));

        if(new_shape[0] == SIZE_MAX) {
            free(new_shape);
            return 1;
        }

        new_shape[0]++;
    }

    double *new_data = NULL;

    if(new_elements) {
        new_data = malloc(new_elements * sizeof(*new_data));

        if(!new_data) {
            free(new_shape);
            return 1;
        }

        if(field->elements)
            memcpy(new_data, field->value, field->elements * sizeof(*new_data));

        if(count)
            memcpy(new_data + field->elements, values, count * sizeof(*new_data));
    }

    free(field->value);
    free(field->shape);
    free(field->view);

    field->value = new_data;
    field->shape = new_shape;
    field->elements = new_elements;
    field->dim = new_dim;
    field->count = new_shape[0];
    field->view = NULL;

    return 0;
}

int ChangeType(FSO_Field *fso, char *name, FSO_FIELD_TYPE type){
    if(!fso || !name) return 1;
    if(type < FSO_NUMBER || type > FSO_STRUCT) return 1;

    FSO_Field *field = GetField(fso, name);
    if(!field) return 1;

    void *value = NULL;

    if(type == FSO_NUMBER){
        value = calloc(1, sizeof(double));
        if(!value) return 1;
    }

    if(type == FSO_STRING){
        value = calloc(1, 1);
        if(!value) return 1;
    }

    free_field_data(field);

    field->type = type;
    field->value = value;
    field->count = type == FSO_NUMBER || type == FSO_STRING ? 1 : 0;
    field->dim = 1;

    return 0;
}



static char field_base_type(FSO_Field *field){
    if(!field) return 'n';

    if(field->type == FSO_NUMBER) return 'n';
    if(field->type == FSO_STRING) return 's';
    if(field->type == FSO_STRUCT) return 'f';

    if(field->type == FSO_ARRAY && field->count > 0 && field->value) return field_base_type((FSO_Field *)field->value);

    return 'n';
}

static int write_indent(FILE *file, size_t indent) {
    for(size_t i = 0; i < indent; i++)
        if(fputs("    ", file) == EOF) return 1;

    return 0;
}
static int write_string(FILE *file, const char *text) {
    if(fputc('"', file) == EOF) return 1;

    for(const unsigned char *p = (const unsigned char *)text; *p; p++) {
        switch(*p) {
            case '"':
                if(fputs("\\\"", file) == EOF) return 1;
                break;
            case '\\':
                if(fputs("\\\\", file) == EOF) return 1;
                break;
            case '\n':
                if(fputs("\\n", file) == EOF) return 1;
                break;
            case '\r':
                if(fputs("\\r", file) == EOF) return 1;
                break;
            case '\t':
                if(fputs("\\t", file) == EOF) return 1;
                break;
            default:
                if(*p < 32 || fputc(*p, file) == EOF) return 1;
                break;
        }
    }

    return fputc('"', file) == EOF;
}

static int write_number_array(FILE *file,const FSO_Field *field,size_t level,size_t *offset) {
    if(level >= field->dim) return 1;
    if(fputc('[', file) == EOF) return 1;

    const double *data = field->value;

    for(size_t i = 0; i < field->shape[level]; i++) {
        if(i && fputs(", ", file) == EOF) return 1;

        if(level + 1 == field->dim) {
            if(*offset >= field->elements) return 1;
            if(!isfinite(data[*offset])) return 1;

            if(fprintf(file, "%.17g", data[*offset]) < 0)
                return 1;

            (*offset)++;
        } else {
            if(write_number_array(file, field, level + 1, offset))
                return 1;
        }
    }

    return fputc(']', file) == EOF;
}
char *type_to_text(const FSO_Field *field) {
    if(!field) return NULL;

    FSO_FIELD_TYPE type = field->type == FSO_ARRAY
        ? field->element_type
        : field->type;

    char base;

    switch(type) {
        case FSO_NUMBER: base = 'n'; break;
        case FSO_STRING: base = 's'; break;
        case FSO_STRUCT: base = 'f'; break;
        default: return NULL;
    }

    size_t dimensions = field->type == FSO_ARRAY ? field->dim : 0;

    if(dimensions > SIZE_MAX - 2) return NULL;

    char *result = malloc(dimensions + 2);

    if(!result) return NULL;

    memset(result, 'l', dimensions);
    result[dimensions] = base;
    result[dimensions + 1] = '\0';

    return result;
}

static int write_value(FILE *file, const FSO_Field *field, size_t indent);

static int write_field(FILE *file, const FSO_Field *field, size_t indent) {
    if(!field || !field->name) return 1;
    if(write_indent(file, indent)) return 1;

    char *type = type_to_text(field);

    if(!type) return 1;

    int result = fprintf(file, "%s:%s = ", field->name, type) < 0;
    free(type);

    if(result) return 1;
    if(write_value(file, field, indent)) return 1;

    return fputs(";\n", file) == EOF;
}

static int write_value(FILE *file, const FSO_Field *field, size_t indent) {
    switch(field->type) {
        case FSO_NUMBER: {
            if(!field->value) return 1;

            double value = *(double *)field->value;

            if(!isfinite(value)) return 1;

            return fprintf(file, "%.17g", value) < 0;
        }

        case FSO_STRING:
            return field->value
                ? write_string(file, field->value)
                : write_string(file, "");

        case FSO_STRUCT: {
            if(fputc('{', file) == EOF) return 1;

            FSO_Field *fields = field->value;

            if(field->count && fputc('\n', file) == EOF)
                return 1;

            for(size_t i = 0; i < field->count; i++)
                if(write_field(file, &fields[i], indent + 1))
                    return 1;

            if(field->count && write_indent(file, indent))
                return 1;

            return fputc('}', file) == EOF;
        }

        case FSO_ARRAY: {
            if(field->element_type == FSO_NUMBER) {
                size_t offset = 0;

                if(!field->shape || !field->dim) return 1;

                if(write_number_array(file, field, 0, &offset))
                    return 1;

                return offset != field->elements;
            }

            if(fputc('[', file) == EOF) return 1;

            FSO_Field *items = field->value;

            for(size_t i = 0; i < field->count; i++) {
                if(i && fputs(", ", file) == EOF) return 1;

                if(write_value(file, &items[i], indent))
                    return 1;
            }

            return fputc(']', file) == EOF;
        }
    }

    return 1;
}
int SaveFso(FSO_Field *root, const char *name) {
    if(!root || root->type != FSO_STRUCT || !name)
        return 1;

    FILE *file = fopen(name, "wb");

    if(!file) return 1;

    FSO_Field *fields = root->value;
    int result = 0;

    for(size_t i = 0; i < root->count; i++) {
        if(write_field(file, &fields[i], 0)) {
            result = 1;
            break;
        }
    }

    if(fclose(file) != 0)
        result = 1;

    return result;
}
