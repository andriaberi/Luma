#pragma once

#include <vector>

#include "parser/ast.h"

namespace luma {

// -d ast: prints the tree to stdout, one node per line, children indented two spaces under their parent.
void dump_ast(const std::vector<VarDecl> &decls);

}  // namespace luma
