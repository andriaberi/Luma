#pragma once

#include <string>

namespace luma {

enum class DumpMode { None, Tokens, Ast, Asm };

struct Args {
    std::string path;
    std::string out;
    DumpMode dump = DumpMode::None;
};

// Handles -h, -v and bad arguments itself: prints, then exits.
Args parse_args(int argc, char **argv);

}  // namespace luma
