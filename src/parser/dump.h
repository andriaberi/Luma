#pragma once

#include <memory>
#include <vector>

#include "parser/ast.h"

namespace luma {

// -d ast: prints the tree to stdout, one node per line, children indented two spaces under their parent.
void dump_ast(const std::vector<std::unique_ptr<Stmt>> &stmts);

}  // namespace luma
