#include "parser/ast.h"

#include <stdlib.h>

#include "source/diag.h"

void list_push(List *list, void *item) {
    if (list->len == list->cap) {
        list->cap = list->cap ? list->cap * 2 : 8;
        list->items = realloc(list->items, list->cap * sizeof *list->items);
        if (!list->items) out_of_memory();
    }
    list->items[list->len++] = item;
}

void *ast_new(size_t size) {
    void *node = calloc(1, size);
    if (!node) out_of_memory();
    return node;
}

Token *ast_token(Token tok) {
    Token *copy = NEW(Token);
    *copy = tok;
    return copy;
}
