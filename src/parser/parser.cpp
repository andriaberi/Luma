#include "parser/parser.h"

#include <format>
#include <memory>
#include <string_view>
#include <vector>

#include "lexer/lexer.h"
#include "parser/ast.h"
#include "source/diag.h"

namespace luma {

namespace {

// The whole file is lexed up front, so lookahead of any distance is just toks_[pos_ + k].
class Parser {
public:
    explicit Parser(const Source &src) {
        Lexer lex(src);
        do {
            toks_.push_back(lex.next());
        } while (toks_.back().kind != TokenKind::Eof);
    }

private:
    // Reading tokens

    // At or past the end, returns the Eof token instead of reading out of bounds.
    const Token &peek_at(size_t k) const {
        return pos_ + k < toks_.size() ? toks_[pos_ + k] : toks_.back();
    }

    const Token &peek() const { return toks_[pos_]; }

    bool check_at(size_t k, TokenKind kind) const { return peek_at(k).kind == kind; }

    bool check(TokenKind kind) const { return check_at(0, kind); }

    // Stays on Eof instead of moving past it.
    Token advance() {
        Token tok = peek();
        if (tok.kind != TokenKind::Eof) pos_++;
        return tok;
    }

    bool match(TokenKind kind) {
        if (!check(kind)) return false;
        advance();
        return true;
    }

    // Syntax errors

    // Fails with "expected <kind> <context>", e.g. "expected ';' after declaration".
    Token expect(TokenKind kind, std::string_view context) {
        Token tok = peek();
        if (match(kind)) return tok;

        const Token &at = pos_ > 0 ? toks_[pos_ - 1] : tok;
        int col = pos_ > 0 ? at.col + static_cast<int>(at.text.size()) : at.col;
        throw CompileError { at.line, col, std::format("expected {} {}", token_desc(kind), context) };
    }

    // Fails with "expected <what>, found <current token>", e.g. "expected expression, found '}'".
    [[noreturn]] void error_expected(std::string_view what) const {
        const Token &tok = peek();
        if (tok.kind == TokenKind::Eof) {
            throw CompileError { tok.line, tok.col, std::format("expected {}, found end of file", what) };
        }
        throw CompileError { tok.line, tok.col, std::format("expected {}, found '{}'", what, tok.text) };
    }

    // Types

    static std::unique_ptr<TypeSpec> make_type(TypeSpecKind kind, const Token &tok) {
        return std::make_unique<TypeSpec>(TypeSpec { .kind = kind, .tok = tok });
    }

    std::unique_ptr<TypeSpec> parse_base_type() {
        Token tok = peek();
        std::unique_ptr<TypeSpec> type;

        switch (tok.kind) {
            case TokenKind::Int:  type = make_type(TypeSpecKind::Int, tok); break;
            case TokenKind::Char: type = make_type(TypeSpecKind::Char, tok); break;
            case TokenKind::Bool: type = make_type(TypeSpecKind::Bool, tok); break;
            case TokenKind::Ident:
                type = make_type(TypeSpecKind::Named, tok);
                type->name = tok;
                break;
            default:
                error_expected("type");
        }
        advance();

        if (type->kind == TypeSpecKind::Named && match(TokenKind::Dot)) {
            type->module = type->name;
            type->name = expect(TokenKind::Ident, "after '.'");
        }
        return type;
    }

    std::unique_ptr<TypeSpec> parse_type() {
        Token tok = peek();

        if (match(TokenKind::At)) {
            auto type = make_type(TypeSpecKind::Pointer, tok);
            type->elem = parse_type();
            return type;
        }

        if (match(TokenKind::LBracket)) {
            auto type = make_type(check(TokenKind::Integer) ? TypeSpecKind::Array : TypeSpecKind::Slice, tok);
            if (type->kind == TypeSpecKind::Array) type->size = advance();
            expect(TokenKind::RBracket, "in array type");
            type->elem = parse_type();
            return type;
        }

        return parse_base_type();
    }

    // Expressions

    static std::unique_ptr<Expr> make_expr(ExprKind kind, const Token &tok) {
        return std::make_unique<Expr>(Expr { .kind = kind, .tok = tok });
    }

    std::unique_ptr<Expr> parse_primary() {
        Token tok = peek();

        switch (tok.kind) {
            case TokenKind::Integer:   advance(); return make_expr(ExprKind::Int, tok);
            case TokenKind::Character: advance(); return make_expr(ExprKind::Char, tok);
            case TokenKind::String:    advance(); return make_expr(ExprKind::String, tok);
            case TokenKind::True:
            case TokenKind::False:     advance(); return make_expr(ExprKind::Bool, tok);
            case TokenKind::Null:      advance(); return make_expr(ExprKind::Null, tok);
            case TokenKind::Ident:     advance(); return make_expr(ExprKind::Name, tok);
            case TokenKind::LParen: {
                advance();
                auto expr = parse_expr();
                expect(TokenKind::RParen, "after expression");
                return expr;
            }
            default:
                error_expected("expression");
        }
    }

    std::unique_ptr<Expr> parse_postfix() {
        auto left = parse_primary();

        while (true) {
            Token tok = peek();
            std::unique_ptr<Expr> expr;

            if (match(TokenKind::LParen)) {
                expr = make_expr(ExprKind::Call, tok);
                if (!check(TokenKind::RParen)) {
                    do {
                        expr->args.push_back(parse_expr());
                    } while (match(TokenKind::Comma));
                }
                expect(TokenKind::RParen, "after arguments");
            } else if (match(TokenKind::LBracket)) {
                auto start = check(TokenKind::DotDot) ? nullptr : parse_expr();
                if (match(TokenKind::DotDot)) {
                    expr = make_expr(ExprKind::Slice, tok);
                    expr->start = std::move(start);
                    if (!check(TokenKind::RBracket)) expr->end = parse_expr();
                } else {
                    expr = make_expr(ExprKind::Index, tok);
                    expr->right = std::move(start);
                }
                expect(TokenKind::RBracket, "after index");
            } else if (match(TokenKind::Dot)) {
                expr = make_expr(ExprKind::Member, expect(TokenKind::Ident, "after '.'"));
            } else {
                break;
            }

            expr->left = std::move(left);
            left = std::move(expr);
        }

        return left;
    }

    std::unique_ptr<Expr> parse_unary() {
        Token tok = peek();

        switch (tok.kind) {
            case TokenKind::At:
            case TokenKind::Amp:
            case TokenKind::Bang:
            case TokenKind::Tilde:
            case TokenKind::Minus: {
                advance();
                auto expr = make_expr(ExprKind::Unary, tok);
                expr->operand = parse_unary();
                return expr;
            }
            default:
                return parse_postfix();
        }
    }

    // Binding power of a binary operator, highest binds tightest; 0 if kind isn't one.
    static int binary_prec(TokenKind kind) {
        using enum TokenKind;
        switch (kind) {
            case Star: case Slash: case Percent: case Amp: case Shl: case Shr: return 6;
            case Plus: case Minus: case Pipe: case Caret:                      return 5;
            case Lt: case Le: case Gt: case Ge:                                return 4;
            case Eq: case Ne:                                                  return 3;
            case AndAnd:                                                       return 2;
            case PipePipe:                                                     return 1;
            default:                                                           return 0;
        }
    }

    // Precedence climbing: the right side only takes operators that bind tighter than op.
    std::unique_ptr<Expr> parse_binary(int min_prec) {
        auto left = parse_unary();

        while (binary_prec(peek().kind) >= min_prec) {
            Token op = advance();
            auto expr = make_expr(ExprKind::Binary, op);
            expr->left = std::move(left);
            expr->right = parse_binary(binary_prec(op.kind) + 1);
            left = std::move(expr);
        }

        return left;
    }

    std::unique_ptr<Expr> parse_expr() { return parse_binary(1); }

    // Declarations

    VarDecl parse_var_decl() {
        Token tok = peek();
        bool is_const = match(TokenKind::Const);
        VarDecl decl { .tok = tok, .is_const = is_const, .type = parse_type() };

        do {
            if (!check(TokenKind::Ident)) error_expected("variable name");
            decl.names.push_back(advance());
            decl.inits.push_back(match(TokenKind::Assign) ? parse_expr() : nullptr);
        } while (match(TokenKind::Comma));

        expect(TokenKind::Semicolon, "after declaration");

        return decl;
    }

public:
    // Program

    std::vector<VarDecl> parse_program() {
        std::vector<VarDecl> decls;
        while (!check(TokenKind::Eof)) decls.push_back(parse_var_decl());
        return decls;
    }

private:
    std::vector<Token> toks_;
    size_t pos_ = 0;
};

}  // namespace

std::vector<VarDecl> parse(const Source &src) {
    return Parser(src).parse_program();
}

}  // namespace luma
