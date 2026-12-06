#ifndef LUMA_AST_H
#define LUMA_AST_H

#include <stddef.h>

#include "lexer/token.h"

// Growable array of node pointers. A zeroed List is empty.
typedef struct {
    void **items;
    int len, cap;
} List;

void list_push(List *list, void *item);

// Zeroed memory for one node, so fields a parse function doesn't set are NULL, 0 or an empty List.
// Nodes are never freed: the compiler exits after one file.
void *ast_new(size_t size);
#define NEW(T) ((T *) ast_new(sizeof(T)))

// A heap copy of tok, for Lists of names (imports, exports).
Token *ast_token(Token tok);

#endif
