#pragma once

#include <memory>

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
    Binary
};

struct Expr {
    ExprKind kind;
    Token tok {};                       // the literal or name; the operator for Unary and Binary
    std::unique_ptr<Expr> operand {};   // Unary
    std::unique_ptr<Expr> left {};      // Binary
    std::unique_ptr<Expr> right {};     // Binary
};

}  // namespace luma
