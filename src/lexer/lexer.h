#pragma once

#include <vector>

#include "lexer/token.h"
#include "source/source.h"

namespace luma {

// Every token of src, ending with TokenKind::Eof. Throws CompileError on a lexical error.
std::vector<Token> tokenize(const Source &src);

}  // namespace luma
