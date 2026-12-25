#include "lexer/lexer.h"

#include <algorithm>
#include <format>
#include <string_view>
#include <vector>

#include "source/diag.h"

namespace luma {

namespace {

bool is_digit(char c) { return c >= '0' && c <= '9'; }
bool is_hex_digit(char c) { return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
bool is_ident_start(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
bool is_ident_char(char c) { return is_ident_start(c) || is_digit(c); }

TokenKind ident_kind(std::string_view text) {
    static constexpr struct { std::string_view word; TokenKind kind; } keywords[] = {
        { "int", TokenKind::Int },         { "long", TokenKind::Long },         { "char", TokenKind::Char },
        { "bool", TokenKind::Bool },
        { "const", TokenKind::Const },     { "struct", TokenKind::Struct },     { "enum", TokenKind::Enum },
        { "fn", TokenKind::Fn },           { "return", TokenKind::Return },
        { "when", TokenKind::When },       { "loop", TokenKind::Loop },
        { "break", TokenKind::Break },     { "continue", TokenKind::Continue },
        { "import", TokenKind::Import },   { "export", TokenKind::Export },
        { "new", TokenKind::New },         { "delete", TokenKind::Delete },
        { "in", TokenKind::In },           { "out", TokenKind::Out },           { "err", TokenKind::Err },
        { "true", TokenKind::True },       { "false", TokenKind::False },       { "null", TokenKind::Null },
        { "_", TokenKind::Underscore },
    };
    for (const auto &keyword : keywords) {
        if (keyword.word == text) return keyword.kind;
    }
    return TokenKind::Ident;
}

bool is_reserved(std::string_view text) {
    return text == "extern" || text == "defer";
}

class Lexer {
public:
    // text starts at line:col of its source.
    Lexer(std::string_view text, int line, int col)
        : p_(text.data()), end_(p_ + text.size()), line_start_(p_ - (col - 1)), line_(line) {}

    // Next token, or TokenKind::Eof at the end (and on every call after that).
    Token next() {
        using enum TokenKind;

        skip_whitespace();

        const char *start = p_;
        int line = line_, col = current_col();

        if (at_end()) return make_token(Eof, start, line, col);

        char c = peek();

        if (is_digit(c)) {
            number(line, col);
            return make_token(Integer, start, line, col);
        }
        if (is_ident_start(c)) {
            while (is_ident_char(peek())) advance();
            std::string_view text(start, p_);
            if (is_reserved(text)) throw CompileError { line, col, std::format("'{}' is reserved", text) };
            return make_token(ident_kind(text), start, line, col);
        }
        if (c == '\'') {
            char_literal();
            return make_token(Character, start, line, col);
        }
        if (c == '"') {
            string_literal();
            return make_token(String, start, line, col);
        }

        advance();
        TokenKind kind;
        switch (c) {
            case '(': kind = LParen; break;
            case ')': kind = RParen; break;
            case '[': kind = LBracket; break;
            case ']': kind = RBracket; break;
            case '{': kind = LBrace; break;
            case '}': kind = RBrace; break;
            case ',': kind = Comma; break;
            case ';': kind = Semicolon; break;
            case ':': kind = Colon; break;
            case '@': kind = At; break;
            case '~': kind = Tilde; break;
            case '.': kind = match('.') ? DotDot : Dot; break;
            case '=': kind = match('>') ? FatArrow : match('=') ? Eq : Assign; break;
            case '!': kind = match('=') ? Ne : Bang; break;
            case '+': kind = match('+') ? Inc : match('=') ? PlusAssign : Plus; break;
            case '-': kind = match('>') ? Arrow : match('-') ? Dec : match('=') ? MinusAssign : Minus; break;
            case '*': kind = match('=') ? StarAssign : Star; break;
            case '/': kind = match('=') ? SlashAssign : Slash; break;
            case '%': kind = match('=') ? PercentAssign : Percent; break;
            case '^': kind = match('=') ? CaretAssign : Caret; break;
            case '&': kind = match('&') ? AndAnd : match('=') ? AmpAssign : Amp; break;
            case '|': kind = match('|') ? PipePipe : match('=') ? PipeAssign : Pipe; break;
            case '<': kind = match('<') ? (match('=') ? ShlAssign : Shl) : match('=') ? Le : Lt; break;
            case '>': kind = match('>') ? (match('=') ? ShrAssign : Shr) : match('=') ? Ge : Gt; break;
            default:
                // Printable characters are quoted as-is; any other byte is shown in hex so the message stays readable.
                if (c >= 32 && c <= 126) {
                    throw CompileError { line, col, std::format("unexpected character '{}'", c) };
                }
                auto byte = static_cast<unsigned char>(c);
                throw CompileError { line, col, std::format("unexpected byte 0x{:02X}", byte) };
        }
        return make_token(kind, start, line, col);
    }

private:
    // Reading characters

    bool at_end() const { return p_ >= end_; }

    // '\0' at the end, so character-class loops stop there.
    char peek() const { return at_end() ? '\0' : *p_; }

    char peek_next() const { return end_ - p_ < 2 ? '\0' : p_[1]; }

    char advance() {
        char c = *p_++;
        if (c == '\n') {
            line_++;
            line_start_ = p_;
        }
        return c;
    }

    bool match(char c) {
        if (at_end() || peek() != c) return false;
        advance();
        return true;
    }

    int current_col() const { return static_cast<int>(p_ - line_start_) + 1; }

    Token make_token(TokenKind kind, const char *start, int line, int col) const {
        return Token { .kind = kind, .text = std::string_view(start, p_), .line = line, .col = col };
    }

    // Whitespace and comments

    void skip_whitespace() {
        while (!at_end()) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                advance();
            } else if (c == '/' && peek_next() == '/') {
                while (!at_end() && peek() != '\n') advance();
            } else if (c == '/' && peek_next() == '*') {
                int line = line_, col = current_col();
                advance();
                advance();
                // Block comments don't nest: the first "*/" ends it.
                while (!(peek() == '*' && peek_next() == '/')) {
                    if (at_end()) throw CompileError { line, col, "unterminated comment" };
                    advance();
                }
                advance();
                advance();
            } else {
                return;
            }
        }
    }

    // Literals

    void escape() {
        int line = line_, col = current_col();
        advance();
        char c = peek();
        if (c == 'x') {
            // p_[2] is safe: p_[1] was a hex digit, so at worst p_[2] is the trailing '\0'.
            if (!is_hex_digit(peek_next()) || !is_hex_digit(p_[2])) {
                throw CompileError { line, col, "'\\x' needs two hex digits" };
            }
            advance();
            advance();
            advance();
        } else if (std::string_view("ntr0\\'\"$").find(c) != std::string_view::npos) {  // \$ is a literal '$'
            advance();
        } else {
            throw CompileError { line, col, "invalid escape sequence" };
        }
    }

    void char_literal() {
        int line = line_, col = current_col();
        advance();
        char c = peek();
        if (c == '\\') {
            escape();
        } else if (c == '\'') {
            throw CompileError { line, col, "empty character literal" };
        } else if (c >= 32 && c <= 126) {  // only printable ASCII; anything else needs an escape (§2.4)
            advance();
        } else if (!at_end() && c != '\n') {  // end of input or line falls through to "unterminated"
            throw CompileError { line_, current_col(), "invalid character in character literal" };
        }
        if (!match('\'')) throw CompileError { line, col, "unterminated character literal" };
    }

    // The expression is left for the parser to lex again.
    void interpolation() {
        int line = line_, col = current_col();
        advance();
        advance();
        while (peek() != '}') {
            // Strings aren't allowed inside, so a '"' means the '}' is missing.
            if (at_end() || peek() == '\n' || peek() == '"') {
                throw CompileError { line, col, "unterminated interpolation" };
            }
            if (peek() == '\'') {
                char_literal();  // may hold a '}'
            } else {
                advance();
            }
        }
        advance();
    }

    void string_literal() {
        int line = line_, col = current_col();
        advance();
        while (peek() != '"') {
            if (at_end() || peek() == '\n') throw CompileError { line, col, "unterminated string literal" };
            if (peek() == '\\') {
                escape();
            } else if (peek() == '$' && peek_next() == '{') {
                interpolation();
            } else {
                advance();
            }
        }
        advance();
    }

    void number(int line, int col) {
        bool hex = peek() == '0' && peek_next() == 'x';
        if (hex) {
            advance();
            advance();
        }
        const char *start = p_;
        while (hex ? is_hex_digit(peek()) : is_digit(peek())) advance();
        if (p_ == start) throw CompileError { line, col, "expected hex digits after '0x'" };

        std::string_view digits(start, p_);
        bool is_long = match('L');
        // Leading zeros don't count. Equal-length digit strings compare like their values.
        digits.remove_prefix(std::min(digits.find_first_not_of('0'), digits.size() - 1));
        // The decimal limits are one past the maximum: they are valid after a unary '-', which only the parser sees.
        std::string_view max = hex ? (is_long ? "FFFFFFFFFFFFFFFF" : "FFFFFFFF")
                                   : (is_long ? "9223372036854775808" : "2147483648");
        if (digits.size() > max.size() || (!hex && digits.size() == max.size() && digits > max)) {
            throw CompileError { line, col, "integer literal is too large" };
        }

        if (is_ident_char(peek())) {
            throw CompileError { line_, current_col(), std::format("invalid character '{}' in number", peek()) };
        }
    }

    const char *p_;
    const char *end_;
    const char *line_start_;  // col = p_ - line_start_ + 1
    int line_;
};

}  // namespace

std::vector<Token> tokenize(const Source &src) {
    return tokenize(src.text, 1, 1);
}

std::vector<Token> tokenize(std::string_view text, int line, int col) {
    Lexer lex(text, line, col);
    std::vector<Token> toks;
    do {
        toks.push_back(lex.next());
    } while (toks.back().kind != TokenKind::Eof);
    return toks;
}

}  // namespace luma
