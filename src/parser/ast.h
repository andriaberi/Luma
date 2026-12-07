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

void *ast_new(size_t size);
#define NEW(T) ((T *) ast_new(sizeof(T)))

// A heap copy of tok, for Lists of names (imports, exports).
Token *ast_token(Token tok);

// Types

typedef enum {
    TYPE_INT,
    TYPE_CHAR,
    TYPE_BOOL,
    TYPE_NAMED,     // Point, m.Point
    TYPE_POINTER,   // @T
    TYPE_ARRAY,     // [N]T
    TYPE_SLICE      // []T
} TypeSpecKind;

typedef struct TypeSpec TypeSpec;

struct TypeSpec {
    TypeSpecKind kind;
    Token tok;          // first token
    TypeSpec *elem;     // POINTER, ARRAY, SLICE
    Token size;         // ARRAY
    Token module;       // NAMED: len 0 without a module prefix
    Token name;         // NAMED
};

// Expressions

typedef enum {
    EXPR_INT,
    EXPR_CHAR,
    EXPR_STRING,
    EXPR_BOOL,          // true, false
    EXPR_NULL,
    EXPR_NAME,
    EXPR_UNARY,         // @ & - ! ~
    EXPR_BINARY
} ExprKind;

typedef struct Expr Expr;

struct Expr {
    ExprKind kind;
    Token tok;          // the literal or name; the operator for UNARY and BINARY
    Expr *operand;      // UNARY
    Expr *left, *right; // BINARY
};

#endif
