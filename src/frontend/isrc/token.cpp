#include <stdlib.h>
#include <string.h>

#include "../include/token.hpp"

Token_T* Init_Token(int type, const char* value) {
    Token_T* t = (Token_T*)calloc(1, sizeof *t);
    if (!t) exit(EXIT_FAILURE);

    t->type = (TType)type;

    size_t n = value ? strlen(value) : 0;
    t->value = (char*)malloc(n + 1);
    t->location.file_id = 0;
    t->location.offset = 0;
    t->location.line = 1;
    t->location.column = 1;

    if (!t->value) exit(EXIT_FAILURE);

    if (value) {
        memcpy(t->value, value, n + 1);
    } else {
        t->value[0] = '\0';
    };

    return t;
}

void Token_Free(Token_T* t) {
    if (t) {
        free(t->value);
        free(t);
    }
}
