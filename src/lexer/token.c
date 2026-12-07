#include "lexer/token.h"

const char *token_name(TokenKind kind) {
    switch (kind) {
        #define X(name, desc) case TOK_##name: return "TOK_" #name;
            TOKENS(X)
        #undef X
    }
    return "?";
}

const char *token_desc(TokenKind kind) {
    switch (kind) {
        #define X(name, desc) case TOK_##name: return desc;
            TOKENS(X)
        #undef X
    }
    return "?";
}
