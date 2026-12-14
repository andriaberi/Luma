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
        case ExprKind::Call:   return "Call";
        case ExprKind::Index:  return "Index";
        case ExprKind::Slice:  return "Slice";
        case ExprKind::Member: return "Member";
    }
    return "?";
}

// Every line starts with the node's depth in the tree, two spaces per level.
void print_line(int depth, std::string_view text) {
    std::cout << std::string(depth * 2, ' ') << text << '\n';
}

void dump_expr(const Expr &expr, int depth) {
    std::string line(expr_kind_name(expr.kind));
    bool bracket = expr.kind == ExprKind::Call || expr.kind == ExprKind::Index || expr.kind == ExprKind::Slice;
    if (!bracket) line += " " + std::string(expr.tok.text);
    print_line(depth, line);

    if (expr.operand) dump_expr(*expr.operand, depth + 1);
    if (expr.left) dump_expr(*expr.left, depth + 1);
    if (expr.right) dump_expr(*expr.right, depth + 1);
    for (const auto &arg : expr.args) dump_expr(*arg, depth + 1);

    // Missing bounds still get a line, so a[..j] and a[i..] print differently.
    if (expr.kind == ExprKind::Slice) {
        for (const auto *bound : { expr.start.get(), expr.end.get() }) {
            if (bound) {
                dump_expr(*bound, depth + 1);
            } else {
                print_line(depth + 1, "None");
            }
        }
    }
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
