#include "parser/dump.h"

#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <variant>

namespace luma {

namespace {

// One lambda per node type, for std::visit.
template <typename... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;
};

std::string type_str(const TypeSpec &type) {
    return std::visit(Overloaded {
        [](const PrimitiveType &t) { return std::string(t.tok.text); },
        [](const NamedType &t) {
            if (t.module.text.empty()) return std::string(t.name.text);
            return std::format("{}.{}", t.module.text, t.name.text);
        },
        [](const PointerType &t) { return "@" + type_str(*t.elem); },
        [](const ArrayType &t) { return std::format("[{}]{}", t.size_text, type_str(*t.elem)); },
        [](const SliceType &t) { return "[]" + type_str(*t.elem); },
    }, type.node);
}

// Every line starts with the node's depth in the tree, two spaces per level.
void print_line(int depth, std::string_view text) {
    std::cout << std::string(depth * 2, ' ') << text << '\n';
}

void dump_expr(const Expr &expr, int depth);

// An optional child still gets a line, so a[..j] and a[i..], or in(a) and in[p](a), print differently.
void dump_optional(const Expr *expr, int depth) {
    if (expr) {
        dump_expr(*expr, depth);
    } else {
        print_line(depth, "None");
    }
}

// Arm is WhenArm or ValueArm: they differ only in the body, which the caller prints.
template <typename Arm>
void dump_arm_head(const Arm &arm, int depth) {
    if (arm.patterns.empty()) {
        print_line(depth, "Arm _");
    } else if (arm.binding) {
        print_line(depth, std::format("Arm {}", arm.binding->text));
    } else {
        print_line(depth, "Arm");
    }
    for (const auto &pattern : arm.patterns) dump_expr(*pattern, depth + 1);
}

void dump_expr(const Expr &expr, int depth) {
    auto line = [depth](std::string_view kind, std::string_view text = {}) {
        print_line(depth, text.empty() ? std::string(kind) : std::format("{} {}", kind, text));
    };
    auto child = [depth](const std::unique_ptr<Expr> &e) { dump_optional(e.get(), depth + 1); };

    std::visit(Overloaded {
        [&](const IntLit &e) { line("Int", e.tok.text); },
        [&](const CharLit &e) { line("Char", e.tok.text); },
        [&](const StringLit &e) { line("String", e.tok.text); },
        [&](const BoolLit &e) { line("Bool", e.tok.text); },
        [&](const NullLit &e) { line("Null", e.tok.text); },
        [&](const Name &e) { line("Name", e.tok.text); },
        [&](const UnaryExpr &e) {
            line("Unary", e.op.text);
            child(e.operand);
        },
        [&](const BinaryExpr &e) {
            line("Binary", e.op.text);
            child(e.left);
            child(e.right);
        },
        [&](const CallExpr &e) {
            line("Call");
            child(e.callee);
            for (const auto &arg : e.args) child(arg);
        },
        [&](const IndexExpr &e) {
            line("Index");
            child(e.target);
            child(e.index);
        },
        [&](const SliceExpr &e) {
            line("Slice");
            child(e.target);
            child(e.start);
            child(e.end);
        },
        [&](const MemberExpr &e) {
            line("Member", e.name.text);
            child(e.target);
        },
        [&](const ArrayLit &e) {
            line("ArrayLit");
            for (const auto &elem : e.elems) child(elem);
        },
        [&](const StructLit &e) {
            std::string path;
            for (const Token &tok : e.path) path += (path.empty() ? "" : ".") + std::string(tok.text);
            line("StructLit", path);
            for (size_t i = 0; i < e.fields.size(); i++) {
                print_line(depth + 1, e.fields[i].text);
                dump_expr(*e.values[i], depth + 2);
            }
        },
        [&](const NewArray &e) {
            line("New", "[]" + type_str(*e.elem));
            child(e.count);
        },
        [&](const NewValue &e) {
            line("New");
            child(e.value);
        },
        [&](const InExpr &e) {
            line("In");
            child(e.path);
            for (const auto &target : e.targets) child(target);
        },
        [&](const Discard &e) { line("Discard", e.tok.text); },
        [&](const TextPart &e) { line("Text", e.tok.text); },
        [&](const InterpolatedString &e) {
            line("Interpolated");
            for (const auto &part : e.parts) child(part);
        },
        [&](const WhenExpr &e) {
            line(e.subject ? "When subject" : "When");
            if (e.subject) child(e.subject);
            for (const auto &arm : e.arms) {
                dump_arm_head(arm, depth + 1);
                dump_expr(*arm.value, depth + 2);
            }
        },
    }, expr.node);
}

void dump_var_decl(const VarDecl &decl, int depth) {
    print_line(depth, std::string("VarDecl ") + (decl.is_const ? "const " : "") + type_str(*decl.type));

    for (size_t i = 0; i < decl.names.size(); i++) {
        print_line(depth + 1, decl.names[i].text);
        if (decl.inits[i]) dump_expr(*decl.inits[i], depth + 2);
    }
}

void dump_stmt(const Stmt &stmt, int depth);

void dump_block(const Block &block, int depth) {
    print_line(depth, "Block");
    for (const auto &child : block.stmts) dump_stmt(*child, depth + 1);
}

void dump_stmt(const Stmt &stmt, int depth) {
    std::visit(Overloaded {
        [&](const VarDecl &s) { dump_var_decl(s, depth); },
        [&](const Block &s) { dump_block(s, depth); },
        // A call or in prints as itself: the statement adds nothing to show.
        [&](const ExprStmt &s) { dump_expr(*s.expr, depth); },
        [&](const AssignStmt &s) {
            print_line(depth, std::format("Assign {}", s.op.text));
            dump_expr(*s.target, depth + 1);
            dump_expr(*s.value, depth + 1);
        },
        [&](const IncDecStmt &s) {
            print_line(depth, std::format("IncDec {}", s.op.text));
            dump_expr(*s.target, depth + 1);
        },
        [&](const ReturnStmt &s) {
            print_line(depth, "Return");
            dump_optional(s.value.get(), depth + 1);
        },
        // A single-condition when prints its condition and body; other arms print patterns, then the body last.
        [&](const WhenStmt &s) {
            print_line(depth, s.single ? "When single" : s.subject ? "When subject" : "When");
            if (s.subject) dump_expr(*s.subject, depth + 1);
            if (s.single) {
                dump_stmt(*s.arms[0].body, depth + 1);
                return;
            }

            for (const auto &arm : s.arms) {
                dump_arm_head(arm, depth + 1);
                dump_stmt(*arm.body, depth + 2);
            }
        },
        [&](const JumpStmt &s) {
            std::string text = s.tok.kind == TokenKind::Break ? "Break" : "Continue";
            if (s.label) text += std::format(" {}", s.label->text);
            print_line(depth, text);
        },
        [&](const LoopStmt &s) {
            print_line(depth, s.label ? std::format("Loop {}", s.label->text) : "Loop");
            if (s.kind == LoopKind::Condition) dump_expr(*s.cond, depth + 1);
            if (s.kind == LoopKind::Range) {
                print_line(depth + 1, "Range");
                dump_stmt(*s.setup[0], depth + 2);
                dump_expr(*s.end, depth + 2);
            }
            if (s.kind == LoopKind::ThreePart) {
                print_line(depth + 1, "Setup");
                for (const auto &child : s.setup) dump_stmt(*child, depth + 2);
                print_line(depth + 1, "Condition");
                dump_optional(s.cond.get(), depth + 2);
                print_line(depth + 1, "Step");
                for (const auto &child : s.step) dump_stmt(*child, depth + 2);
            }
            dump_block(s.body, depth + 1);
        },
        [&](const DeleteStmt &s) {
            print_line(depth, "Delete");
            dump_expr(*s.target, depth + 1);
        },
        // The text is always last, after the path and overwrite flag if present.
        [&](const OutputStmt &s) {
            print_line(depth, s.tok.kind == TokenKind::Out ? "Out" : "Err");
            if (s.path) dump_expr(*s.path, depth + 1);
            if (s.overwrite) dump_expr(*s.overwrite, depth + 1);
            dump_expr(*s.text, depth + 1);
        },
    }, stmt.node);
}

void dump_decl(const Decl &decl) {
    std::visit(Overloaded {
        [](const VarDecl &var) { dump_var_decl(var, 0); },
        [](const FnDecl &fn) {
            print_line(0, std::format("FnDecl {}{}", fn.name.text, fn.result ? " -> " + type_str(*fn.result) : ""));
            for (const auto &param : fn.params) {
                print_line(1, std::format("Param {} {}", type_str(*param.type), param.name.text));
            }
            dump_block(fn.body, 1);
        },
        [](const StructDecl &st) {
            print_line(0, std::format("StructDecl {}", st.name.text));
            for (const auto &field : st.fields) dump_var_decl(field, 1);
        },
        [](const EnumDecl &en) {
            print_line(0, std::format("EnumDecl {}", en.name.text));
            for (const auto &variant : en.variants) {
                print_line(1, std::format("Variant {}", variant.name.text));
                for (const auto &field : variant.fields) dump_var_decl(field, 2);
            }
        },
    }, decl.node);
}

}  // namespace

void dump_ast(const Program &program) {
    for (const auto &name : program.imports) print_line(0, std::format("Import {}", name.text));
    for (const auto &decl : program.decls) dump_decl(decl);
    for (const auto &name : program.exports) print_line(0, std::format("Export {}", name.text));
}

}  // namespace luma
