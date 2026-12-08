#include <iostream>

#include "args.h"
#include "lexer/dump.h"
#include "source/diag.h"
#include "source/source.h"

int main(int argc, char **argv) {
    using namespace luma;

    Args args = parse_args(argc, argv);
    Source src = read_source(args.path);

    try {
        if (args.dump == DumpMode::Tokens) {
            dump_tokens(src);
            return 0;
        }
    } catch (const CompileError &e) {
        std::cout.flush();  // -d output printed so far comes before the error
        report(src, e);
        return 1;
    }

    if (args.dump == DumpMode::Ast || args.dump == DumpMode::Asm) {
        std::cerr << "luma: -d " << (args.dump == DumpMode::Ast ? "ast" : "asm") << " is not implemented yet\n";
        return 1;
    }

    std::cerr << "luma: compiler not implemented yet\n";
    return 1;
}
