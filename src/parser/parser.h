#pragma once

#include <vector>

#include "parser/ast.h"
#include "source/source.h"

namespace luma {

// Throws CompileError on the first syntax error.
std::vector<std::unique_ptr<Stmt>> parse(const Source &src);

}  // namespace luma
