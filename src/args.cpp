#include "args.h"

#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

namespace luma {

namespace {

constexpr std::string_view version = "0.1.0";

void usage(std::ostream &out) {
    out << "usage: luma <file.luma> [-o out | -d tokens|ast|asm]\n";
}

[[noreturn]] void bad_args(std::string_view msg, std::string_view arg) {
    std::cerr << "luma: " << msg << " '" << arg << "'\n";
    usage(std::cerr);
    std::exit(1);
}

}  // namespace

Args parse_args(int argc, char **argv) {
    std::vector<std::string_view> args_in(argv, argv + argc);
    Args args;

    if (argc < 2) {
        usage(std::cerr);
        std::exit(1);
    }

    if (args_in[1] == "-h") {
        usage(std::cout);
        std::exit(0);
    }

    if (args_in[1] == "-v") {
        std::cout << "luma " << version << '\n';
        std::exit(0);
    }

    if (args_in[1].starts_with('-')) bad_args("unknown option", args_in[1]);

    args.path = args_in[1];

    // The only forms are "file" and "file -o out | -d mode".
    if (argc == 2) return args;
    if (argc == 3) bad_args("missing value after", args_in[2]);
    if (argc > 4) bad_args("unexpected argument", args_in[4]);

    std::string_view flag = args_in[2], value = args_in[3];

    if (flag == "-o") {
        args.out = value;
    } else if (flag == "-d") {
        if (value == "tokens") {
            args.dump = DumpMode::Tokens;
        } else if (value == "ast") {
            args.dump = DumpMode::Ast;
        } else if (value == "asm") {
            args.dump = DumpMode::Asm;
        } else {
            bad_args("unknown dump value", value);
        }
    } else {
        bad_args("unknown option", flag);
    }

    return args;
}

}  // namespace luma
