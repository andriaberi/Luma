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
