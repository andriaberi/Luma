#include "lexer/dump.h"

#include <algorithm>
#include <format>
#include <iostream>
#include <vector>

#include "lexer/lexer.h"
#include "lexer/token.h"

namespace luma {

namespace {

int digits(int n) {
    int d = 1;
    for (; n >= 10; n /= 10) d++;
    return d;
}

}  // namespace

void dump_tokens(const Source &src) {
    // Size each column to this file: line and col by digit count, kind by the longest name used.
    int lines = 1, col = 1, max_col = 1;
    for (char c : src.text) {
        if (c == '\n') {
            lines++;
            col = 1;
        } else {
            max_col = std::max(max_col, ++col);
        }
    }

    std::vector<Token> toks;
    Lexer lex(src);
    do {
        toks.push_back(lex.next());
    } while (toks.back().kind != TokenKind::Eof);

    size_t kind_w = 0;
    for (const Token &tok : toks) kind_w = std::max(kind_w, token_name(tok.kind).size());

    int line_w = digits(lines), col_w = digits(max_col);

    for (const Token &tok : toks) {
        std::cout << std::format("{:>{}}:{:<{}} ", tok.line, line_w, tok.col, col_w);
        if (tok.text.empty()) {
            std::cout << token_name(tok.kind) << '\n';  // Eof has no lexeme, so skip the padding
        } else {
            std::cout << std::format("{:<{}} {}\n", token_name(tok.kind), kind_w, tok.text);
        }
    }
}

}  // namespace luma
