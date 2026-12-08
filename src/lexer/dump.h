#pragma once

#include "source/source.h"

namespace luma {

// -d tokens: prints every token of src to stdout as "line:col KIND lexeme", columns aligned.
// Throws CompileError on a lexical error, before printing anything.
void dump_tokens(const Source &src);

}  // namespace luma
