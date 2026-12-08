#pragma once

#include <string>

#include "source/source.h"

namespace luma {

// An error in the source at line:col (1-based; col counts bytes). Thrown by the lexer and parser.
struct CompileError {
    int line, col;
    std::string message;
};

// Prints "path:line:col: error: <message>", the source line and a ^ under col (placed by characters).
void report(const Source &src, const CompileError &e);

}  // namespace luma
