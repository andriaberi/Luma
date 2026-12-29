#include "checker/checker.h"

#include <format>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "lexer/token.h"
#include "overloaded.h"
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
        if (!scopes_.back().try_emplace(name.text, Symbol { kind, name }).second) {
            throw CompileError { name.line, name.col,
                                 std::format("'{}' is already declared in this scope", name.text) };
        }
    }

public:
    // Program

    void check_program(const Program &program) {
        scopes_.emplace_back();
        for (const Token &name : program.imports) declare(name, SymbolKind::Module);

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
    }

private:
    std::vector<std::unordered_map<std::string_view, Symbol>> scopes_;  // [0] is the module's
};

}  // namespace

void check(const Program &program) {
    Checker().check_program(program);
}

}  // namespace luma
