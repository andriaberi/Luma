#pragma once

#include <memory>
#include <string_view>
#include <variant>
#include <vector>

#include "lexer/token.h"

namespace luma {

struct TypeSpec;
struct Expr;

// Types

struct PrimitiveType {
    Token tok;  // int, long, char, bool
};

struct NamedType {
    Token module {};  // empty text without a module prefix
    Token name;
};

struct PointerType {
    Token tok;  // '@'
    std::unique_ptr<TypeSpec> elem;
};

struct ArrayType {
    Token tok;  // '['
    std::unique_ptr<Expr> size;
    std::string_view size_text;  // the size's source text, for -d ast
    std::unique_ptr<TypeSpec> elem;
};

struct SliceType {
    Token tok;  // '['
    std::unique_ptr<TypeSpec> elem;
};

struct TypeSpec {
    std::variant<PrimitiveType, NamedType, PointerType, ArrayType, SliceType> node;
};

// Expressions

struct IntLit {
    Token tok;
};

struct CharLit {
    Token tok;
};

struct StringLit {
    Token tok;
};

struct BoolLit {
    Token tok;  // true, false
};

struct NullLit {
    Token tok;
};

struct Name {
    Token tok;
};

struct UnaryExpr {
    Token op;  // @ & - ! ~
    std::unique_ptr<Expr> operand;
};

struct BinaryExpr {
    Token op;
    std::unique_ptr<Expr> left, right;
};

struct CallExpr {
    Token tok;  // '('
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> args;
};

struct IndexExpr {
    Token tok;  // '['
    std::unique_ptr<Expr> target, index;
};

struct SliceExpr {
    Token tok;  // '['
    std::unique_ptr<Expr> target;
    std::unique_ptr<Expr> start, end;  // nullptr in a[..j] and a[i..]
};

struct MemberExpr {
    std::unique_ptr<Expr> target;
    Token name;
};

struct Expr {
    std::variant<IntLit, CharLit, StringLit, BoolLit, NullLit, Name, UnaryExpr, BinaryExpr, CallExpr, IndexExpr,
                 SliceExpr, MemberExpr>
        node;
};

// Declarations

struct VarDecl {
    Token tok {};                                   // 'const' or the type's first token
    bool is_const = false;
    std::unique_ptr<TypeSpec> type {};
    std::vector<Token> names {};
    std::vector<std::unique_ptr<Expr>> inits {};    // one per name, nullptr without an initializer
};

}  // namespace luma
