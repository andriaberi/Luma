#include "args.h"

#include <format>
#include <iostream>
#include <string_view>
#include <vector>

#include "source/diag.h"

namespace luma {

namespace {

constexpr std::string_view version = "0.1.0";

constexpr std::string_view usage = "usage: luma <file.luma> [-o out | -d tokens|ast|asm]";

FatalError bad_args(std::string_view msg, std::string_view arg) {
    return FatalError(std::format("luma: {} '{}'\n{}", msg, arg, usage));
}

}  // namespace

std::optional<Args> parse_args(int argc, char **argv) {
    std::vector<std::string_view> args_in(argv, argv + argc);
    Args args;

    if (argc < 2) throw FatalError(std::string(usage));

    if (args_in[1] == "-h") {
        std::cout << usage << '\n';
        return std::nullopt;
    }

    if (args_in[1] == "-v") {
        std::cout << "luma " << version << '\n';
        return std::nullopt;
    }

    if (args_in[1].starts_with('-')) throw bad_args("unknown option", args_in[1]);

    args.path = args_in[1];

    // The only forms are "file" and "file -o out | -d mode".
    if (argc == 2) return args;
    if (argc == 3) throw bad_args("missing value after", args_in[2]);
    if (argc > 4) throw bad_args("unexpected argument", args_in[4]);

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
            throw bad_args("unknown dump value", value);
        }
    } else {
        throw bad_args("unknown option", flag);
    }

    return args;
}

}  // namespace luma
