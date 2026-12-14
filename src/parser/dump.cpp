#include "parser/dump.h"

#include <iostream>
#include <string>
#include <string_view>

namespace luma {

namespace {

std::string type_str(const TypeSpec &type) {
    switch (type.kind) {
        case TypeSpecKind::Pointer: return "@" + type_str(*type.elem);
        case TypeSpecKind::Array:   return "[" + std::string(type.size.text) + "]" + type_str(*type.elem);
        case TypeSpecKind::Slice:   return "[]" + type_str(*type.elem);
        case TypeSpecKind::Named:
            if (type.module.text.empty()) return std::string(type.name.text);
            return std::string(type.module.text) + "." + std::string(type.name.text);
        default:                    return std::string(type.tok.text);
    }
}

std::string_view expr_kind_name(ExprKind kind) {
    switch (kind) {
        case ExprKind::Int:    return "Int";
        case ExprKind::Char:   return "Char";
        case ExprKind::String: return "String";
        case ExprKind::Bool:   return "Bool";
        case ExprKind::Null:   return "Null";
        case ExprKind::Name:   return "Name";
        case ExprKind::Unary:  return "Unary";
        case ExprKind::Binary: return "Binary";
    }
    return "?";
}

// Every line starts with the node's depth in the tree, two spaces per level.
void print_line(int depth, std::string_view text) {
    std::cout << std::string(depth * 2, ' ') << text << '\n';
}

void dump_expr(const Expr &expr, int depth) {
    print_line(depth, std::string(expr_kind_name(expr.kind)) + " " + std::string(expr.tok.text));

    if (expr.operand) dump_expr(*expr.operand, depth + 1);
    if (expr.left) dump_expr(*expr.left, depth + 1);
    if (expr.right) dump_expr(*expr.right, depth + 1);
}

}  // namespace

void dump_ast(const std::vector<VarDecl> &decls) {
    for (const VarDecl &decl : decls) {
        print_line(0, std::string("VarDecl ") + (decl.is_const ? "const " : "") + type_str(*decl.type));

        for (size_t i = 0; i < decl.names.size(); i++) {
            print_line(1, decl.names[i].text);
            if (decl.inits[i]) dump_expr(*decl.inits[i], 2);
        }
    }
}

}  // namespace luma
