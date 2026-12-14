#pragma once

#include <memory>
#include <vector>

#include "lexer/token.h"

namespace luma {

// Types

enum class TypeSpecKind {
    Int,
    Char,
    Bool,
    Named,      // Point, m.Point
    Pointer,    // @T
    Array,      // [N]T
    Slice       // []T
};

struct TypeSpec {
    TypeSpecKind kind;
    Token tok {};                       // first token
    std::unique_ptr<TypeSpec> elem {};  // Pointer, Array, Slice
    Token size {};                      // Array
    Token module {};                    // Named: empty text without a module prefix
    Token name {};                      // Named
};

// Expressions

enum class ExprKind {
    Int,
    Char,
    String,
    Bool,       // true, false
    Null,
    Name,
    Unary,      // @ & - ! ~
    Binary,
    Call,       // f(x)
    Index,      // a[i]
    Slice,      // a[i..j]
    Member      // p.x
};

struct Expr {
    ExprKind kind;
    Token tok {};                                   // literal, name, operator, bracket, or Member's name
    std::unique_ptr<Expr> operand {};               // Unary
    std::unique_ptr<Expr> left {};                  // Binary; the target for Call, Index, Slice, Member
    std::unique_ptr<Expr> right {};                 // Binary, Index
    std::vector<std::unique_ptr<Expr>> args {};     // Call
    std::unique_ptr<Expr> start {};                 // Slice, nullptr in a[..j]
    std::unique_ptr<Expr> end {};                   // Slice, nullptr in a[i..]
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
