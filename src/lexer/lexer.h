#pragma once

#include "lexer/token.h"
#include "source/source.h"

namespace luma {

class Lexer {
public:
    explicit Lexer(const Source &src);

    // Next token, or TokenKind::Eof at the end (and on every call after that).
    // Throws CompileError on a lexical error.
    Token next();

private:
    bool at_end() const;
    char peek() const;
    char peek_next() const;
    char advance();
    bool match(char c);
    int current_col() const;
    Token make_token(TokenKind kind, const char *start, int line, int col) const;

    void skip_whitespace();
    void escape();
    void char_literal();
    void interpolation();
    void string_literal();
    void number(int line, int col);

    const Source &src_;
    const char *p_;
    const char *line_start_;  // col = p_ - line_start_ + 1
    int line_ = 1;
};

}  // namespace luma
