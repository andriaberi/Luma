#pragma once

#include <stdexcept>
#include <string>

#include "source/source.h"

namespace luma {

// An error that ends the run before compiling, such as bad arguments or an unreadable file.
// what() is the whole message; main prints it and exits 1.
struct FatalError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// An error in the source at line:col (1-based; col counts bytes). Thrown by the lexer and parser.
struct CompileError : std::runtime_error {
    int line, col;

    CompileError(int at_line, int at_col, const std::string &message)
        : std::runtime_error(message), line(at_line), col(at_col) {}
};

// Prints "path:line:col: error: <message>", the source line and a ^ under col (placed by characters).
void report(const Source &src, const CompileError &e);

}  // namespace luma
