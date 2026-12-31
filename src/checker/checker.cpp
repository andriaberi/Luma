#include "checker/checker.h"

#include <format>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "lexer/token.h"
#include "overloaded.h"
#include "parser/ast.h"
#include "source/diag.h"

namespace luma {

namespace {

enum class SymbolKind { Variable, Function, Struct, Enum, Module };

struct Symbol {
    SymbolKind kind;
    Token name;
};

class Checker {
    // Scopes

    void declare(const Token &name, SymbolKind kind) {
        if (scopes_.size() > 1) {
            auto it = scopes_[0].find(name.text);
            if (it != scopes_[0].end() && it->second.kind == SymbolKind::Module) {
                throw CompileError { name.line, name.col,
                                     std::format("'{}' is an imported module and cannot be shadowed", name.text) };
            }
        }

        if (!scopes_.back().try_emplace(name.text, Symbol { kind, name }).second) {
            throw CompileError { name.line, name.col,
                                 std::format("'{}' is already declared in this scope", name.text) };
        }
    }

    // The innermost declaration of the name, or nullptr if there is none.
    const Symbol *lookup(const Token &name) const {
        for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
            auto it = scope->find(name.text);
            if (it != scope->end()) return &it->second;
        }
        return nullptr;
    }

    // Expressions

    void check_expr(const Expr &expr) {
        std::visit(Overloaded {
            [this](const Name &e) {
                if (!lookup(e.tok)) {
                    throw CompileError { e.tok.line, e.tok.col,
                                         std::format("'{}' is not declared", e.tok.text) };
                }
            },
            [](const auto &) {},
        }, expr.node);
    }

    // Statements

    void check_block(const Block &block) {
        scopes_.emplace_back();
        check_stmts(block.stmts);
        scopes_.pop_back();
    }

    bool in_loop_labeled(const Token &name) const {
        for (const auto &label : loops_) {
            if (label && label->text == name.text) return true;
        }
        return false;
    }

    void check_loop(const LoopStmt &loop) {
        if (loop.label && in_loop_labeled(*loop.label)) {
            throw CompileError { loop.label->line, loop.label->col,
                                 std::format("an enclosing loop is already labeled '{}'", loop.label->text) };
        }

        scopes_.emplace_back();  // for the setup's variables; the body has its own
        loops_.push_back(loop.label);
        check_stmts(loop.setup);
        check_block(loop.body);
        scopes_.pop_back();
        loops_.pop_back();
    }

    void check_when_arm(const WhenArm &arm) {
        scopes_.emplace_back();
        if (arm.binding) declare(*arm.binding, SymbolKind::Variable);
        check_stmt(*arm.body);
        scopes_.pop_back();
    }

    void check_when(const WhenStmt &when) {
        for (const WhenArm &arm : when.arms) check_when_arm(arm);
    }

    void check_jump(const JumpStmt &jump) {
        if (loops_.empty()) {
            throw CompileError { jump.tok.line, jump.tok.col,
                                 std::format("'{}' outside a loop", jump.tok.text) };
        }
        if (!jump.label || in_loop_labeled(*jump.label)) return;

        throw CompileError { jump.label->line, jump.label->col,
                             std::format("no enclosing loop is labeled '{}'", jump.label->text) };
    }

    void check_stmt(const Stmt &stmt) {
        std::visit(Overloaded {
            [this](const VarDecl &s) {
                for (const Token &name : s.names) declare(name, SymbolKind::Variable);
            },
            [this](const Block &s) { check_block(s); },
            [this](const LoopStmt &s) { check_loop(s); },
            [this](const WhenStmt &s) { check_when(s); },
            [this](const JumpStmt &s) { check_jump(s); },
            [this](const AssignStmt &s) { check_expr(*s.target); check_expr(*s.value); },
            [](const auto &) {},  // the kinds not handled yet
        }, stmt.node);
    }

    void check_stmts(const std::vector<std::unique_ptr<Stmt>> &stmts) {
        for (const auto &stmt : stmts) check_stmt(*stmt);
    }

    // Top level

    void check_fn(const FnDecl &fn) {
        scopes_.emplace_back();  // shared by the parameters and the body
        for (const Param &param : fn.params) declare(param.name, SymbolKind::Variable);
        check_stmts(fn.body.stmts);
        scopes_.pop_back();
    }

public:
    // Program

    void check_program(const Program &program) {
        scopes_.emplace_back();
        for (const Token &name : program.imports) declare(name, SymbolKind::Module);

        // Every top-level name is declared before any body is checked, so their order doesn't matter.
        for (const Decl &decl : program.decls) {
            std::visit(Overloaded {
                [this](const VarDecl &d) {
                    for (const Token &name : d.names) declare(name, SymbolKind::Variable);
                },
                [this](const FnDecl &d) { declare(d.name, SymbolKind::Function); },
                [this](const StructDecl &d) { declare(d.name, SymbolKind::Struct); },
                [this](const EnumDecl &d) { declare(d.name, SymbolKind::Enum); },
            }, decl.node);
        }

        for (const Decl &decl : program.decls) {
            if (const auto *fn = std::get_if<FnDecl>(&decl.node)) check_fn(*fn);
        }
    }

private:
    std::vector<std::unordered_map<std::string_view, Symbol>> scopes_;  // [0] is the module's
    std::vector<std::optional<Token>> loops_;  // labels of the enclosing loops, innermost last
};

}  // namespace

void check(const Program &program) {
    Checker().check_program(program);
}

}  // namespace luma
