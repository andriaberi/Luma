#pragma once

#include <optional>
#include <string>

namespace luma {

enum class DumpMode { None, Tokens, Ast, Asm };

struct Args {
    std::string path;
    std::string out;
    DumpMode dump = DumpMode::None;
};

// Prints usage for -h and the version for -v, then returns nothing: there is nothing left to do.
// Throws FatalError on bad arguments.
std::optional<Args> parse_args(int argc, char **argv);

}  // namespace luma
