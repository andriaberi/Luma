#pragma once

#include "parser/ast.h"
#include "source/source.h"

namespace luma {

// Throws CompileError on the first syntax error.
Program parse(const Source &src);

}  // namespace luma
