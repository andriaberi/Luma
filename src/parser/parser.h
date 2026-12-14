#pragma once

#include <vector>

#include "parser/ast.h"
#include "source/source.h"

namespace luma {

// Throws CompileError on the first syntax error.
std::vector<VarDecl> parse(const Source &src);

}  // namespace luma
