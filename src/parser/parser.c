#include <stdbool.h>
#include <stdlib.h>

#include "lexer/lexer.h"
#include "source/diag.h"
#include "todo.h"

// The whole file is lexed up front, so lookahead of any distance is just toks[pos + k].
typedef struct {
    const Source *src;
    Token *toks;
    int count;
    int pos;
} Parser;

// Up to and including TOK_EOF.
static Token *lex_all(const Source *src, int *count) {
    Lexer lex = lexer_init(src);
    Token *toks = NULL;
    int len = 0, cap = 0;

    Token tok;
    do {
        tok = lexer_next(&lex);
        if (len == cap) {
            cap = cap ? cap * 2 : 8;
            toks = realloc(toks, cap * sizeof *toks);
            if (!toks) out_of_memory();
        }
        toks[len++] = tok;
    } while (tok.kind != TOK_EOF);

    *count = len;
    return toks;
}

// At or past the end, returns the EOF token instead of reading out of bounds.
static Token peek_at(const Parser *p, int k) {
    TODO(p, k);
}

static Token peek(const Parser *p) {
    TODO(p);
}

static bool check_at(const Parser *p, int k, TokenType kind) {
    TODO(p, k, kind);
}

static bool check(const Parser *p, TokenType kind) {
    TODO(p, kind);
}

// Stays on EOF instead of moving past it.
static Token advance(Parser *p) {
    TODO(p);
}

static bool match(Parser *p, TokenType kind) {
    TODO(p, kind);
}
