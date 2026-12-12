#include <stdlib.h>
#include <string.h>

#include "../include/ast.hpp"

char* Subira_Strdup( const char* s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char* p = (char*)malloc(n + 1);
    if (!p) exit(EXIT_FAILURE);
    memcpy(p, s, n + 1);
    return p;
}

AST_T* Init_AST(int type) {
    AST_T* a = (AST_T*)calloc(1, sizeof *a);
    if (!a) exit(EXIT_FAILURE);
    a->type = (AST_Type)type;
    a->location.file_id = 0;
    a->location.offset = 0;
    a->location.line = 1;
    a->location.column = 1;
    return a;
}
