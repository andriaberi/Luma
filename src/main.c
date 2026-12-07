#include <stdio.h>

#include "args.h"
#include "lexer/dump.h"
#include "source/source.h"

int main(int argc, char **argv) {
    Args args = args_parse(argc, argv);
    Source src = source_read(args.path);

    if (args.dump == DUMP_TOKENS) {
        dump_tokens(&src);
        return 0;
    }

    if (args.dump == DUMP_AST || args.dump == DUMP_ASM) {
        fprintf(stderr, "luma: -d %s is not implemented yet\n", args.dump == DUMP_AST ? "ast" : "asm");
        return 1;
    }

    fprintf(stderr, "luma: compiler not implemented yet\n");
    return 1;
}
