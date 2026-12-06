#include <stdbool.h>
#include <stdlib.h>

#include "lexer/lexer.h"
#include "parser/ast.h"
#include "source/diag.h"
#include "todo.h"

// The whole file is lexed up front, so lookahead of any distance is just toks[pos + k].
typedef struct {
    const Source *src;
    Token *toks;
    int len;
    int pos;
} Parser;

// Up to and including TOK_EOF.
static Token *lex_all(const Source *src, int *len) {
    Lexer lex = lexer_init(src);
    Token *toks = NULL;
    int n = 0, cap = 0;

    Token tok;
    do {
        tok = lexer_next(&lex);
        if (n == cap) {
            cap = cap ? cap * 2 : 8;
            toks = realloc(toks, cap * sizeof *toks);
            if (!toks) out_of_memory();
        }
        toks[n++] = tok;
    } while (tok.kind != TOK_EOF);

    *len = n;
    return toks;
}

// Reading tokens

// At or past the end, returns the EOF token instead of reading out of bounds.
static Token peek_at(const Parser *p, int k) {
    if (p->pos + k >= p->len) return p->toks[p->len - 1];
    return p->toks[p->pos + k];
}

static Token peek(const Parser *p) {
    return p->toks[p->pos];
}

static bool check_at(const Parser *p, int k, TokenType kind) {
    return peek_at(p, k).kind == kind;
}

static bool check(const Parser *p, TokenType kind) {
    return check_at(p, 0, kind);
}

// Stays on EOF instead of moving past it.
static Token advance(Parser *p) {
    Token tok = peek(p);
    if (tok.kind != TOK_EOF) p->pos++;
    return tok;
}

static bool match(Parser *p, TokenType kind) {
    if (!check(p, kind)) return false;
    advance(p);
    return true;
}

// Syntax errors

// Fails with "expected <kind> <context>", e.g. "expected ';' after declaration". Points just after
// the previous token: a missing ';' belongs at the end of its line, not at the next line's first token.
static Token expect(Parser *p, TokenType kind, const char *context) {
    Token tok = peek(p);
    if (match(p, kind)) return tok;

    Token at = p->pos > 0 ? p->toks[p->pos - 1] : tok;
    int col = p->pos > 0 ? at.col + at.len : at.col;
    error_at(p->src, at.line, col, "expected %s %s", token_desc(kind), context);
}

// Fails with "expected <what>, found <current token>", e.g. "expected expression, found '}'".
_Noreturn static void error_expected(const Parser *p, const char *what) {
    Token tok = peek(p);
    if (tok.kind == TOK_EOF) error_at(p->src, tok.line, tok.col, "expected %s, found end of file", what);
    error_at(p->src, tok.line, tok.col, "expected %s, found '%.*s'", what, tok.len, tok.start);
}

// Types

static TypeSpec *make_type(TypeSpecKind kind, Token tok) {
    TypeSpec *type = NEW(TypeSpec);
    type->kind = kind;
    type->tok = tok;
    return type;
}

static TypeSpec *parse_base_type(Parser *p) {
    Token tok = peek(p);
    TypeSpec *type;

    switch (tok.kind) {
        case TOK_INT:  type = make_type(TYPE_INT, tok); break;
        case TOK_CHAR: type = make_type(TYPE_CHAR, tok); break;
        case TOK_BOOL: type = make_type(TYPE_BOOL, tok); break;
        case TOK_IDENT:
            type = make_type(TYPE_NAMED, tok);
            type->name = tok;
            break;
        default:
            error_expected(p, "type");
    }
    advance(p);

    if (type->kind == TYPE_NAMED && match(p, TOK_DOT)) {
        type->module = type->name;
        type->name = expect(p, TOK_IDENT, "after '.'");
    }
    return type;
}

// Prefixes nest left to right: in []@Node the slice is outermost, so each prefix wraps the type after it.
static TypeSpec *parse_type(Parser *p) {
    Token tok = peek(p);

    if (match(p, TOK_AT)) {
        TypeSpec *type = make_type(TYPE_POINTER, tok);
        type->elem = parse_type(p);
        return type;
    }

    if (match(p, TOK_LBRACKET)) {
        TypeSpec *type = make_type(check(p, TOK_INTEGER) ? TYPE_ARRAY : TYPE_SLICE, tok);
        if (type->kind == TYPE_ARRAY) type->size = advance(p);
        expect(p, TOK_RBRACKET, "in array type");
        type->elem = parse_type(p);
        return type;
    }

    return parse_base_type(p);
}
