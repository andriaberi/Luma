#pragma once

#include <string_view>
#include <vector>

#include "lexer/token.h"
#include "source/source.h"

namespace luma {

// Every token of src, ending with TokenKind::Eof. Throws CompileError on a lexical error.
std::vector<Token> tokenize(const Source &src);

// The same for a piece of a source that starts at line:col, such as an interpolated expression.
// Token positions are those in the whole source.
std::vector<Token> tokenize(std::string_view text, int line, int col);

}  // namespace luma
