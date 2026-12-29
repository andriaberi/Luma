#pragma once

#include "parser/ast.h"

namespace luma {

// Throws CompileError on the first error, such as a name declared twice.
void check(const Program &program);

}  // namespace luma
