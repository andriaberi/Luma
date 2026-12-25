#pragma once

#include <memory>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "lexer/token.h"

namespace luma {

struct TypeSpec;
struct Expr;

// Types

struct PrimitiveType {
    Token tok;  // int, long, char, bool
};

struct NamedType {
    Token module {};  // empty text without a module prefix
    Token name;
};

struct PointerType {
    Token tok;  // '@'
    std::unique_ptr<TypeSpec> elem;
};

struct ArrayType {
    Token tok;  // '['
    std::unique_ptr<Expr> size;
    std::string_view size_text;  // the size's source text, for -d ast
    std::unique_ptr<TypeSpec> elem;
};

struct SliceType {
    Token tok;  // '['
    std::unique_ptr<TypeSpec> elem;
};

struct TypeSpec {
    std::variant<PrimitiveType, NamedType, PointerType, ArrayType, SliceType> node;
};

// Expressions

struct IntLit {
    Token tok;
};

struct CharLit {
    Token tok;
};

struct StringLit {
    Token tok;
};

struct BoolLit {
    Token tok;  // true, false
};

struct NullLit {
    Token tok;
};

struct Name {
    Token tok;
};

struct UnaryExpr {
    Token op;  // @ & - ! ~
    std::unique_ptr<Expr> operand;
};

struct BinaryExpr {
    Token op;
    std::unique_ptr<Expr> left, right;
};

struct CallExpr {
    Token tok;  // '('
    std::unique_ptr<Expr> callee;
    std::vector<std::unique_ptr<Expr>> args;
};

struct IndexExpr {
    Token tok;  // '['
    std::unique_ptr<Expr> target, index;
};

struct SliceExpr {
    Token tok;  // '['
    std::unique_ptr<Expr> target;
    std::unique_ptr<Expr> start, end;  // nullptr in a[..j] and a[i..]
};

struct MemberExpr {
    std::unique_ptr<Expr> target;
    Token name;
};

struct ArrayLit {
    Token tok;  // '['
    std::vector<std::unique_ptr<Expr>> elems;
};

struct StructLit {
    std::vector<Token> path;                    // Point; m.Expr.Num
    std::vector<Token> fields;
    std::vector<std::unique_ptr<Expr>> values;  // one per field
};

struct NewArray {
    Token tok;  // 'new'
    std::unique_ptr<Expr> count;
    std::unique_ptr<TypeSpec> elem;
};

struct NewValue {
    Token tok;                    // 'new'
    std::unique_ptr<Expr> value;  // a StructLit, or a variant without fields such as Color.Red
};

struct InExpr {
    Token tok;                   // 'in'
    std::unique_ptr<Expr> path;  // nullptr for standard input
    std::vector<std::unique_ptr<Expr>> targets;
};

struct Discard {
    Token tok;  // '_', only as a target of InExpr
};

struct TextPart {
    Token tok;  // raw text, escapes not decoded; only in an InterpolatedString
};

struct InterpolatedString {
    Token tok {};
    std::vector<std::unique_ptr<Expr>> parts {};  // TextPart or any expression, in order
};

struct ValueArm {
    Token tok {};
    std::vector<std::unique_ptr<Expr>> patterns {};  // empty for '_'
    std::optional<Token> binding {};                 // subject arms only: `Num n`
    std::unique_ptr<Expr> value {};
};

struct WhenExpr {
    Token tok {};
    std::unique_ptr<Expr> subject {};  // nullptr for condition arms
    std::vector<ValueArm> arms {};
};

struct Expr {
    std::variant<IntLit, CharLit, StringLit, BoolLit, NullLit, Name, UnaryExpr, BinaryExpr, CallExpr, IndexExpr,
                 SliceExpr, MemberExpr, ArrayLit, StructLit, NewArray, NewValue, InExpr, Discard, WhenExpr,
                 TextPart, InterpolatedString>
        node;
};

// Declarations

struct VarDecl {
    Token tok {};                                 // 'const' or the type's first token
    bool is_const = false;
    std::unique_ptr<TypeSpec> type {};
    std::vector<Token> names {};
    std::vector<std::unique_ptr<Expr>> inits {};  // one per name, nullptr without an initializer
};

// Statements

struct Stmt;

struct Block {
    Token tok {};
    std::vector<std::unique_ptr<Stmt>> stmts {};
};

struct ExprStmt {
    std::unique_ptr<Expr> expr;
};

struct AssignStmt {
    Token op;  // = += -= ...
    std::unique_ptr<Expr> target, value;
};

struct IncDecStmt {
    Token op;
    std::unique_ptr<Expr> target;
};

struct ReturnStmt {
    Token tok;
    std::unique_ptr<Expr> value;  // nullptr if no return value
};

struct WhenArm {
    Token tok {};
    std::vector<std::unique_ptr<Expr>> patterns {};  // empty for '_'
    std::optional<Token> binding {};                 // subject arms only: `Num n`
    std::unique_ptr<Stmt> body {};
};

struct WhenStmt {
    Token tok {};
    std::unique_ptr<Expr> subject {};  // nullptr for condition arms
    bool single = false;               // `when [cond] => stmt`: subject is the condition, one arm
    std::vector<WhenArm> arms {};
};

struct JumpStmt {
    Token tok {};  // 'break' or 'continue'
    std::optional<Token> label {};
};

enum class LoopKind { Forever, Condition, Range, ThreePart };

struct LoopStmt {
    Token tok {};
    std::optional<Token> label {};
    LoopKind kind = LoopKind::Forever;
    std::vector<std::unique_ptr<Stmt>> setup {};  // Range: only `int i = start`
    std::unique_ptr<Expr> end {};                 // Range only
    std::unique_ptr<Expr> cond {};                // nullptr if none
    std::vector<std::unique_ptr<Stmt>> step {};
    Block body {};
};

struct DeleteStmt {
    Token tok;
    std::unique_ptr<Expr> target {};
};

struct OutputStmt {
    Token tok {};                        // 'out' or 'err'
    std::unique_ptr<Expr> path {};       // out only, nullptr if none
    std::unique_ptr<Expr> overwrite {};  // out only, nullptr if none
    std::unique_ptr<Expr> text {};
};

struct Stmt {
    std::variant<VarDecl, Block, ExprStmt, AssignStmt, IncDecStmt, ReturnStmt, WhenStmt, JumpStmt, LoopStmt,
                 DeleteStmt, OutputStmt> node;
};

// Top level

struct Param {
    std::unique_ptr<TypeSpec> type {};
    Token name {};
};

struct FnDecl {
    Token tok {};  // 'fn'
    Token name {};
    std::vector<Param> params {};
    std::unique_ptr<TypeSpec> result {};  // nullptr if it returns nothing
    Block body {};
};

struct StructDecl {
    Token tok {};  // 'struct'
    Token name {};
    std::vector<VarDecl> fields {};  // one per field line, never const
};

struct Variant {
    Token name {};
    std::vector<VarDecl> fields {};
};

struct EnumDecl {
    Token tok {};  // 'enum'
    Token name {};
    std::vector<Variant> variants {};
};

struct Decl {
    std::variant<VarDecl, FnDecl, StructDecl, EnumDecl> node;
};

struct Program {
    std::vector<Token> imports {};  // module names
    std::vector<Decl> decls {};
    std::vector<Token> exports {};  // empty without an export list
};

}  // namespace luma
