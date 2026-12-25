#include "parser/parser.h"

#include <format>
#include <memory>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "lexer/lexer.h"
#include "parser/ast.h"
#include "source/diag.h"

namespace luma {

namespace {

// The whole file is lexed up front, so lookahead of any distance is just toks_[pos_ + k].
class Parser {
public:
    explicit Parser(const Source &src) : toks_(tokenize(src)) {}

private:
    // For an interpolated expression: depth is the nesting around it.
    Parser(std::vector<Token> toks, int depth) : toks_(std::move(toks)), depth_(depth) {}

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

    // Nesting

    // Every recursive cycle passes through parse_type, parse_unary or parse_block, which each hold one of these.
    // Without the limit, input such as ((((...)))) overflows the stack here, in the AST printer and in the AST
    // destructors.
    class DepthGuard {
    public:
        explicit DepthGuard(Parser &p) : p_(p) {
            if (p_.depth_ == max_depth) {
                const Token &tok = p_.peek();
                throw CompileError { tok.line, tok.col, std::format("nesting deeper than {} levels", max_depth) };
            }
            p_.depth_++;
        }

        ~DepthGuard() { p_.depth_--; }

        DepthGuard(const DepthGuard &) = delete;
        DepthGuard &operator=(const DepthGuard &) = delete;

    private:
        Parser &p_;
    };

    // Types

    template <typename Node>
    static std::unique_ptr<TypeSpec> make_type(Node node) {
        return std::make_unique<TypeSpec>(TypeSpec { std::move(node) });
    }

    std::unique_ptr<TypeSpec> parse_base_type() {
        Token tok = peek();

        switch (tok.kind) {
            case TokenKind::Int:
            case TokenKind::Long:
            case TokenKind::Char:
            case TokenKind::Bool:
                advance();
                return make_type(PrimitiveType { tok });
            case TokenKind::Ident:
                // m.Expr is a type from an imported module.
                advance();
                if (!match(TokenKind::Dot)) return make_type(NamedType { .name = tok });
                return make_type(NamedType { .module = tok, .name = expect(TokenKind::Ident, "after '.'") });
            default:
                error_expected("type");
        }
    }

    std::unique_ptr<TypeSpec> parse_type() {
        DepthGuard guard(*this);
        Token tok = peek();

        if (match(TokenKind::At)) return make_type(PointerType { tok, parse_type() });

        if (match(TokenKind::LBracket)) {
            if (match(TokenKind::RBracket)) return make_type(SliceType { tok, parse_type() });

            // The size is kept as written, so -d ast prints [N + 1] rather than the expression tree.
            const char *size_start = peek().text.data();
            auto size = parse_expr();
            const Token &size_end = toks_[pos_ - 1];
            std::string_view size_text(size_start, size_end.text.data() + size_end.text.size());
            expect(TokenKind::RBracket, "in array type");
            return make_type(ArrayType { tok, std::move(size), size_text, parse_type() });
        }

        return parse_base_type();
    }

    // Expressions

    template <typename Node>
    static std::unique_ptr<Expr> make_expr(Node node) {
        return std::make_unique<Expr>(Expr { std::move(node) });
    }

    // At least one element: [] has no type to take, so it is an error (§5.2).
    std::unique_ptr<Expr> parse_array_lit() {
        Token tok = advance();

        ArrayLit lit { tok, {} };
        do {
            lit.elems.push_back(parse_expr());
        } while (match(TokenKind::Comma));

        expect(TokenKind::RBracket, "after elements");
        return make_expr(std::move(lit));
    }

    // Rule 3: up to three dot-separated names followed by '{' are a structure literal's type.
    // Otherwise only the first name is taken, and parse_postfix reads the dots as member accesses.
    std::unique_ptr<Expr> parse_name_or_struct_lit() {
        // Name i is at offset 2 * i and the dot before it at 2 * i - 1, so the token after n names is at 2 * n - 1.
        size_t n = 1;
        while (n < 3 && check_at(2 * n - 1, TokenKind::Dot) && check_at(2 * n, TokenKind::Ident)) n++;
        if (!check_at(2 * n - 1, TokenKind::LBrace)) return make_expr(Name { advance() });

        StructLit lit;
        for (size_t i = 0; i < n; i++) {
            if (i > 0) advance();  // '.'
            lit.path.push_back(advance());
        }
        advance();  // '{'

        // Point {} is valid: omitted fields take their defaults.
        if (!check(TokenKind::RBrace)) {
            do {
                if (!check(TokenKind::Ident)) error_expected("field name");
                lit.fields.push_back(advance());
                expect(TokenKind::Colon, "after field name");
                lit.values.push_back(parse_expr());
            } while (match(TokenKind::Comma));
        }

        expect(TokenKind::RBrace, "after fields");
        return make_expr(std::move(lit));
    }

    // new [n]T, or new followed by a structure or variant: new Point { x: 1 }, new Color.Red.
    std::unique_ptr<Expr> parse_new() {
        Token tok = advance();

        if (match(TokenKind::LBracket)) {
            auto count = parse_expr();
            expect(TokenKind::RBracket, "after array size");
            return make_expr(NewArray { tok, std::move(count), parse_type() });
        }

        if (check(TokenKind::Ident)) {
            auto value = parse_name_or_struct_lit();
            // Without a body the dots are still part of the name, not member accesses on the new pointer:
            // new Color.Red, new m.Expr.Leaf. After a body, as in new Point {}.x, they are left to parse_postfix.
            if (std::holds_alternative<Name>(value->node)) {
                for (int i = 0; i < 2 && match(TokenKind::Dot); i++) {
                    value = make_expr(MemberExpr { std::move(value), expect(TokenKind::Ident, "after '.'") });
                }
            }
            return make_expr(NewValue { tok, std::move(value) });
        }

        error_expected("'[' or type name");
    }

    std::unique_ptr<Expr> parse_in() {
        Token tok = advance();

        InExpr expr { tok, nullptr, {} };
        if (match(TokenKind::LBracket)) {
            expr.path = parse_expr();
            expect(TokenKind::RBracket, "after path");
        }

        expect(TokenKind::LParen, "after 'in'");
        do {
            // Rule 8: '_' skips a word, and is accepted only here, not by parse_expr.
            if (check(TokenKind::Underscore)) {
                expr.targets.push_back(make_expr(Discard { advance() }));
            } else {
                expr.targets.push_back(parse_expr());
            }
        } while (match(TokenKind::Comma));
        expect(TokenKind::RParen, "after targets");

        return make_expr(std::move(expr));
    }

    // Everything before the body. Arm is WhenArm or ValueArm.
    template <typename Arm>
    void parse_arm_head(Arm &arm, bool subject) {
        if (!match(TokenKind::Underscore)) {
            arm.patterns.push_back(parse_expr());
            if (subject) {
                while (match(TokenKind::Comma)) arm.patterns.push_back(parse_expr());
                // No expression is followed directly by an identifier, so one here is a binding.
                if (check(TokenKind::Ident)) arm.binding = advance();
            }
        }

        expect(TokenKind::FatArrow, "after 'when' arm");
    }

    ValueArm parse_value_arm(bool subject) {
        ValueArm arm { .tok = peek() };
        parse_arm_head(arm, subject);
        arm.value = parse_expr();
        expect(TokenKind::Semicolon, "after 'when' value arm");
        return arm;
    }

    std::unique_ptr<Expr> parse_when_expr() {
        WhenExpr expr { .tok = advance() };
        if (match(TokenKind::LBracket)) {
            expr.subject = parse_expr();
            expect(TokenKind::RBracket, "to close 'when' subject");
        }

        expect(TokenKind::LBrace, "to open 'when' arms");
        do {  // at least one arm
            expr.arms.push_back(parse_value_arm(expr.subject != nullptr));
        } while (!check(TokenKind::RBrace) && !check(TokenKind::Eof));
        expect(TokenKind::RBrace, "to close 'when'");
        return make_expr(std::move(expr));
    }

    // An interpolated string is only valid as a whole output text, which parse_output_text reads.
    std::unique_ptr<Expr> parse_string_lit() {
        Token tok = advance();
        size_t i = find_interpolation(tok.text, 0);
        if (i != std::string_view::npos) {
            throw CompileError { tok.line, tok.col + static_cast<int>(i),
                                 "interpolation is only allowed as the text of 'out' or 'err'" };
        }
        return make_expr(StringLit { tok });
    }

    std::unique_ptr<Expr> parse_primary() {
        Token tok = peek();

        switch (tok.kind) {
            case TokenKind::Integer:   advance(); return make_expr(IntLit { tok });
            case TokenKind::Character: advance(); return make_expr(CharLit { tok });
            case TokenKind::String:               return parse_string_lit();
            case TokenKind::True:
            case TokenKind::False:     advance(); return make_expr(BoolLit { tok });
            case TokenKind::Null:      advance(); return make_expr(NullLit { tok });
            case TokenKind::LBracket:             return parse_array_lit();
            case TokenKind::Ident:                return parse_name_or_struct_lit();
            case TokenKind::New:                  return parse_new();
            case TokenKind::In:                   return parse_in();
            case TokenKind::When:                 return parse_when_expr();
            case TokenKind::LParen: {  // parentheses only group, so they leave no node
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
        auto expr = parse_primary();

        while (true) {
            Token tok = peek();

            if (match(TokenKind::LParen)) {
                std::vector<std::unique_ptr<Expr>> args;
                if (!check(TokenKind::RParen)) {
                    do {
                        args.push_back(parse_expr());
                    } while (match(TokenKind::Comma));
                }
                expect(TokenKind::RParen, "after arguments");
                expr = make_expr(CallExpr { tok, std::move(expr), std::move(args) });
            } else if (match(TokenKind::LBracket)) {
                // a[i] and a[i..j] start alike; a '..' after the first expression makes it a slice.
                auto start = check(TokenKind::DotDot) ? nullptr : parse_expr();
                if (match(TokenKind::DotDot)) {
                    auto end = check(TokenKind::RBracket) ? nullptr : parse_expr();
                    expect(TokenKind::RBracket, "after index");
                    expr = make_expr(SliceExpr { tok, std::move(expr), std::move(start), std::move(end) });
                } else {
                    expect(TokenKind::RBracket, "after index");
                    expr = make_expr(IndexExpr { tok, std::move(expr), std::move(start) });
                }
            } else if (match(TokenKind::Dot)) {
                expr = make_expr(MemberExpr { std::move(expr), expect(TokenKind::Ident, "after '.'") });
            } else {
                break;
            }
        }

        return expr;
    }

    std::unique_ptr<Expr> parse_unary() {
        DepthGuard guard(*this);
        Token tok = peek();

        switch (tok.kind) {
            case TokenKind::At:
            case TokenKind::Amp:
            case TokenKind::Bang:
            case TokenKind::Tilde:
            case TokenKind::Minus:
                advance();
                return make_expr(UnaryExpr { tok, parse_unary() });
            default:
                return parse_postfix();
        }
    }

    // Binding power of a binary operator, highest binds tightest; 0 if kind isn't one.
    // Unlike C, & and shifts bind like *, and | and ^ like +, so flags & MASK == 0 needs no parentheses (§4).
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
            left = make_expr(BinaryExpr { op, std::move(left), parse_binary(binary_prec(op.kind) + 1) });
        }

        return left;
    }

    std::unique_ptr<Expr> parse_expr() { return parse_binary(1); }

    // Interpolation

    // Index of the first "${" in text at or after i, or npos.
    static size_t find_interpolation(std::string_view text, size_t i) {
        while (i < text.size()) {
            if (text.substr(i).starts_with("${")) return i;
            i += text[i] == '\\' ? 2 : 1;  // "\${" is plain text
        }
        return std::string_view::npos;
    }

    // Index of the '}' that closes the interpolation whose expression starts at i. The lexer made sure there is one.
    static size_t interpolation_end(std::string_view text, size_t i) {
        while (text[i] != '}') {
            if (text[i] == '\'') {  // a character literal may hold a '}'
                i += text[i + 1] == '\\' ? 3 : 2;
                while (text[i] != '\'') i++;
            }
            i++;
        }
        return i;
    }

    std::unique_ptr<Expr> parse_interpolated_string() {
        Token tok = advance();
        InterpolatedString str { .tok = tok };

        auto slice = [&](size_t start, size_t end) {
            Token part = tok;
            part.text = tok.text.substr(start, end - start);
            part.col += static_cast<int>(start);
            return part;
        };
        auto add_text = [&](size_t start, size_t end) {
            if (start < end) str.parts.push_back(make_expr(TextPart { slice(start, end) }));
        };

        size_t pos = 1;  // after the opening quote
        size_t start;
        while ((start = find_interpolation(tok.text, pos)) != std::string_view::npos) {
            add_text(pos, start);
            pos = interpolation_end(tok.text, start + 2) + 1;

            // The '}' is included so that errors at the end of the expression name it.
            Token code = slice(start + 2, pos);
            Parser inner(tokenize(code.text, code.line, code.col), depth_);
            str.parts.push_back(inner.parse_expr());
            inner.expect(TokenKind::RBrace, "after interpolated expression");
        }
        add_text(pos, tok.text.size() - 1);

        return make_expr(std::move(str));
    }

    std::unique_ptr<Expr> parse_output_text() {
        bool interpolated = check(TokenKind::String) && find_interpolation(peek().text, 0) != std::string_view::npos;
        return interpolated ? parse_interpolated_string() : parse_expr();
    }

    // Declarations

    // Without the ';', since a range loop's declaration is followed by '..' instead.
    VarDecl parse_decl_body() {
        Token tok = peek();
        bool is_const = match(TokenKind::Const);
        VarDecl decl { .tok = tok, .is_const = is_const, .type = parse_type() };

        do {
            if (!check(TokenKind::Ident)) error_expected("variable name");
            decl.names.push_back(advance());
            decl.inits.push_back(match(TokenKind::Assign) ? parse_expr() : nullptr);
        } while (match(TokenKind::Comma));

        return decl;
    }

    VarDecl parse_var_decl() {
        VarDecl decl = parse_decl_body();
        expect(TokenKind::Semicolon, "after declaration");
        return decl;
    }

    // Statements

    template <typename Node>
    static std::unique_ptr<Stmt> make_stmt(Node node) {
        return std::make_unique<Stmt>(Stmt { std::move(node) });
    }

    bool is_decl_start() const {
        size_t k = 0;
        while (check_at(k, TokenKind::At)) k++;

        if (check_at(k, TokenKind::Const) || check_at(k, TokenKind::Int) ||
            check_at(k, TokenKind::Long) || check_at(k, TokenKind::Char) ||
            check_at(k, TokenKind::Bool) || check_at(k, TokenKind::LBracket)) return true;

        if (check_at(k, TokenKind::Ident)) {
            k++;
            if (check_at(k, TokenKind::Dot) && check_at(k + 1, TokenKind::Ident)) k += 2;
            return check_at(k, TokenKind::Ident);
        }

        return false;
    }

    static bool is_assign_op(TokenKind kind) {
        return  kind == TokenKind::Assign ||
                kind == TokenKind::PlusAssign || kind == TokenKind::MinusAssign ||
                kind == TokenKind::StarAssign || kind == TokenKind::SlashAssign ||
                kind == TokenKind::PercentAssign || kind == TokenKind::AmpAssign ||
                kind == TokenKind::PipeAssign || kind == TokenKind::CaretAssign ||
                kind == TokenKind::ShlAssign || kind == TokenKind::ShrAssign;
    }

    Block parse_block() {
        DepthGuard guard(*this);
        Block block { .tok = expect(TokenKind::LBrace, "to open block") };
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) block.stmts.push_back(parse_stmt());
        expect(TokenKind::RBrace, "to close block");
        return block;
    }

    // Takes a parsed first expression, since a loop must see what follows it to tell a condition from a statement.
    std::unique_ptr<Stmt> finish_simple_stmt(std::unique_ptr<Expr> target) {
        if (check(TokenKind::Inc) || check(TokenKind::Dec)) {
            return make_stmt(IncDecStmt { advance(), std::move(target) });
        }

        if (!is_assign_op(peek().kind)) {
            if (std::holds_alternative<CallExpr>(target->node) || std::holds_alternative<InExpr>(target->node)) {
                return make_stmt(ExprStmt { std::move(target) });
            }
            error_expected("assignment, '++', or '--'");
        }
        Token op = advance();

        std::unique_ptr<Expr> value = parse_expr();

        return make_stmt(AssignStmt { op, std::move(target), std::move(value) });
    }

    std::unique_ptr<Stmt> parse_simple_stmt() { return finish_simple_stmt(parse_expr()); }

    ReturnStmt parse_return_stmt() {
        ReturnStmt stmt { advance(), (check(TokenKind::Semicolon) ? nullptr : parse_expr()) };
        expect(TokenKind::Semicolon, "after return statement");
        return stmt;
    }

    std::unique_ptr<Stmt> parse_arm_body() {
        DepthGuard guard(*this);
        if (is_decl_start()) error_expected("statement (declarations are not allowed in a 'when' arm)");
        return parse_stmt();
    }

    WhenArm parse_when_arm(bool subject) {
        WhenArm arm { .tok = peek() };
        parse_arm_head(arm, subject);
        arm.body = parse_arm_body();
        return arm;
    }

    // do/while: a 'when' needs at least one arm.
    std::vector<WhenArm> parse_when_arms(bool subject) {
        std::vector<WhenArm> arms;
        do {
            arms.push_back(parse_when_arm(subject));
        } while (!check(TokenKind::RBrace) && !check(TokenKind::Eof));
        expect(TokenKind::RBrace, "to close 'when'");
        return arms;
    }

    WhenStmt parse_when_stmt() {
        WhenStmt stmt { .tok = advance() };
        if (match(TokenKind::LBrace)) {
            stmt.arms = parse_when_arms(false);
            return stmt;
        }

        if (!match(TokenKind::LBracket)) error_expected("'[' or '{' after 'when'");
        stmt.subject = parse_expr();
        expect(TokenKind::RBracket, "to close 'when' subject");

        if (match(TokenKind::LBrace)) {
            stmt.arms = parse_when_arms(true);
            return stmt;
        }

        if (!match(TokenKind::FatArrow)) error_expected("'=>' or '{' after 'when' subject");
        stmt.single = true;
        stmt.arms.push_back(WhenArm { .tok = peek() });
        stmt.arms.back().body = parse_arm_body();
        return stmt;
    }

    JumpStmt parse_jump_stmt() {
        JumpStmt stmt { .tok = advance() };
        if (check(TokenKind::Ident)) stmt.label = advance();
        expect(TokenKind::Semicolon, "after 'break' or 'continue'");
        return stmt;
    }

    // Rule 4: the token after the first part decides between a condition, a range and three parts.
    void parse_loop_config(LoopStmt &stmt) {
        if (is_decl_start()) {
            VarDecl decl = parse_decl_body();
            if (match(TokenKind::DotDot)) {
                if (decl.tok.kind != TokenKind::Int || decl.names.size() != 1 || !decl.inits[0]) {
                    throw CompileError { decl.tok.line, decl.tok.col,
                                         "a range loop must start with 'int name = start'" };
                }
                stmt.kind = LoopKind::Range;
                stmt.setup.push_back(make_stmt(std::move(decl)));
                stmt.end = parse_expr();
                return;
            }
            stmt.setup.push_back(make_stmt(std::move(decl)));
        } else if (!check(TokenKind::Semicolon)) {
            auto expr = parse_expr();
            if (check(TokenKind::RBracket)) {
                stmt.kind = LoopKind::Condition;
                stmt.cond = std::move(expr);
                return;
            }
            stmt.setup.push_back(finish_simple_stmt(std::move(expr)));
            while (match(TokenKind::Comma)) stmt.setup.push_back(parse_simple_stmt());
        }

        stmt.kind = LoopKind::ThreePart;
        expect(TokenKind::Semicolon, "after loop setup");
        if (!check(TokenKind::Semicolon) && !check(TokenKind::RBracket)) stmt.cond = parse_expr();
        if (check(TokenKind::RBracket)) {
            throw CompileError { peek().line, peek().col, "loop configuration has 0, 1, or 3 parts, not 2" };
        }
        expect(TokenKind::Semicolon, "after loop condition");

        if (!check(TokenKind::RBracket)) {
            do {
                stmt.step.push_back(parse_simple_stmt());
            } while (match(TokenKind::Comma));
        }
    }

    LoopStmt parse_loop_stmt() {
        LoopStmt stmt { .tok = advance() };
        if (check(TokenKind::Ident)) stmt.label = advance();

        if (match(TokenKind::LBracket)) {
            parse_loop_config(stmt);
            expect(TokenKind::RBracket, "to close 'loop' configuration");
        }

        stmt.body = parse_block();
        return stmt;
    }

    DeleteStmt parse_delete_stmt() {
        DeleteStmt stmt { .tok = advance() };
        stmt.target = parse_expr();

        expect(TokenKind::Semicolon, "after 'delete' statement");
        return stmt;
    }

    void parse_output_params(OutputStmt &stmt) {
        if (!match(TokenKind::LBracket)) return;

        stmt.path = parse_expr();
        if (match(TokenKind::Comma)) stmt.overwrite = parse_expr();
        expect(TokenKind::RBracket, "after 'out' configuration");
    }

    OutputStmt parse_output_stmt() {
        OutputStmt stmt { .tok = advance() };
        bool is_out = stmt.tok.kind == TokenKind::Out;

        if (is_out) parse_output_params(stmt);

        expect(TokenKind::LParen, is_out ? "after 'out'" : "after 'err'");
        stmt.text = parse_output_text();
        expect(TokenKind::RParen, "after text");
        expect(TokenKind::Semicolon, is_out ? "after 'out' statement" : "after 'err' statement");
        return stmt;
    }

    std::unique_ptr<Stmt> parse_stmt() {
        if (is_decl_start()) {
            return make_stmt(parse_var_decl());
        }

        switch (peek().kind) {
            case TokenKind::LBrace:
                return make_stmt(parse_block());
            case TokenKind::Return:
                return make_stmt(parse_return_stmt());
            case TokenKind::When:
                return make_stmt(parse_when_stmt());
            case TokenKind::Break:
            case TokenKind::Continue:
                return make_stmt(parse_jump_stmt());
            case TokenKind::Loop:
                return make_stmt(parse_loop_stmt());
            case TokenKind::Delete:
                return make_stmt(parse_delete_stmt());
            case TokenKind::Out:
            case TokenKind::Err:
                return make_stmt(parse_output_stmt());
            default: {
                std::unique_ptr<Stmt> simple_stmt = parse_simple_stmt();
                expect(TokenKind::Semicolon, "after statement");
                return simple_stmt;
            }
        }
    }

    // Top level

    FnDecl parse_fn_decl() {
        FnDecl decl { .tok = advance() };
        decl.name = expect(TokenKind::Ident, "after 'fn'");

        expect(TokenKind::LParen, "after function name");
        if (!check(TokenKind::RParen)) {
            do {
                Param param { .type = parse_type() };
                param.name = expect(TokenKind::Ident, "after parameter type");
                decl.params.push_back(std::move(param));
            } while (match(TokenKind::Comma));
        }
        expect(TokenKind::RParen, "after parameters");

        if (match(TokenKind::Arrow)) decl.result = parse_type();
        decl.body = parse_block();
        return decl;
    }

    std::vector<VarDecl> parse_fields() {
        std::vector<VarDecl> fields;
        expect(TokenKind::LBrace, "to open fields");
        while (!check(TokenKind::RBrace) && !check(TokenKind::Eof)) {
            if (check(TokenKind::Const)) error_expected("type");  // parse_var_decl would accept it
            fields.push_back(parse_var_decl());
        }
        expect(TokenKind::RBrace, "to close fields");
        return fields;
    }

    StructDecl parse_struct_decl() {
        StructDecl decl { .tok = advance() };
        decl.name = expect(TokenKind::Ident, "after 'struct'");
        decl.fields = parse_fields();
        return decl;
    }

    std::vector<Variant> parse_variants() {
        std::vector<Variant> variants;
        expect(TokenKind::LBrace, "to open variants");
        do {
            if (!check(TokenKind::Ident)) error_expected("variant name");
            Variant variant { .name = advance() };
            if (check(TokenKind::LBrace)) variant.fields = parse_fields();
            variants.push_back(std::move(variant));
        } while (match(TokenKind::Comma) && !check(TokenKind::RBrace));  // a trailing comma is allowed
        expect(TokenKind::RBrace, "to close variants");
        return variants;
    }

    EnumDecl parse_enum_decl() {
        EnumDecl decl { .tok = advance() };
        decl.name = expect(TokenKind::Ident, "after 'enum'");
        decl.variants = parse_variants();
        return decl;
    }

    Decl parse_decl() {
        switch (peek().kind) {
            case TokenKind::Fn:     return Decl { parse_fn_decl() };
            case TokenKind::Struct: return Decl { parse_struct_decl() };
            case TokenKind::Enum:   return Decl { parse_enum_decl() };
            default:
                if (!is_decl_start()) error_expected("declaration");
                return Decl { parse_var_decl() };
        }
    }

    Token parse_import() {
        advance();
        Token name = expect(TokenKind::Ident, "after 'import'");
        expect(TokenKind::Semicolon, "after module name");
        return name;
    }

    std::vector<Token> parse_export() {
        std::vector<Token> names;
        advance();
        expect(TokenKind::LParen, "after 'export'");
        do {
            if (!check(TokenKind::Ident)) error_expected("name to export");
            names.push_back(advance());
        } while (match(TokenKind::Comma));
        expect(TokenKind::RParen, "after exported names");
        expect(TokenKind::Semicolon, "after 'export' list");
        return names;
    }

public:
    // Program

    Program parse_program() {
        Program program;
        while (check(TokenKind::Import)) program.imports.push_back(parse_import());
        while (!check(TokenKind::Export) && !check(TokenKind::Eof)) program.decls.push_back(parse_decl());
        if (check(TokenKind::Export)) {
            program.exports = parse_export();
            if (!check(TokenKind::Eof)) error_expected("end of file after 'export' list");
        }
        return program;
    }

private:
    static constexpr int max_depth = 256;

    std::vector<Token> toks_;
    size_t pos_ = 0;
    int depth_ = 0;
};

}  // namespace

Program parse(const Source &src) {
    return Parser(src).parse_program();
}

}  // namespace luma
