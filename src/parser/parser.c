#include <stdbool.h>
#include <stdlib.h>

#include "lexer/lexer.h"
#include "source/diag.h"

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
