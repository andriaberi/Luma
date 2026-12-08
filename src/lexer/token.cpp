#include "lexer/token.h"

namespace luma {

std::string_view token_name(TokenKind kind) {
    switch (kind) {
        #define X(id, name, desc) case TokenKind::id: return "TOK_" #name;
            LUMA_TOKENS(X)
        #undef X
    }
    return "?";
}

std::string_view token_desc(TokenKind kind) {
    switch (kind) {
        #define X(id, name, desc) case TokenKind::id: return desc;
            LUMA_TOKENS(X)
        #undef X
    }
    return "?";
}

}  // namespace luma
