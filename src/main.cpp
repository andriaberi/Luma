#include <iostream>
#include <optional>

#include "args.h"
#include "checker/checker.h"
#include "lexer/dump.h"
#include "parser/dump.h"
#include "parser/parser.h"
#include "source/diag.h"
#include "source/source.h"

int main(int argc, char **argv) {
    using namespace luma;

    std::optional<Args> args;
    Source src;
    try {
        args = parse_args(argc, argv);
        if (!args) return 0;
        src = read_source(args->path);
    } catch (const FatalError &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    try {
        if (args->dump == DumpMode::Tokens) {
            dump_tokens(src);
            return 0;
        }
        if (args->dump == DumpMode::Ast) {
            dump_ast(parse(src));
            return 0;
        }

        check(parse(src));
    } catch (const CompileError &e) {
        std::cout.flush();  // -d output printed so far comes before the error
        report(src, e);
        return 1;
    }

    if (args->dump == DumpMode::Asm) {
        std::cerr << "luma: -d asm is not implemented yet\n";
        return 1;
    }

    std::cerr << "luma: compiler not implemented yet\n";
    return 1;
}
