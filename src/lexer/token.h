#pragma once

#include <string_view>

namespace luma {

// X(kind, name in -d tokens after "TOK_", how it reads in error messages)
#define LUMA_TOKENS(X) \
    X(Eof,           EOF,            "end of file")  \
    X(Ident,         IDENT,          "identifier")   \
    X(Integer,       INTEGER,        "integer")      \
    X(Character,     CHARACTER,      "character")    \
    X(String,        STRING,         "string")       \
    X(Int,           INT,            "'int'")        \
    X(Long,          LONG,           "'long'")       \
    X(Char,          CHAR,           "'char'")       \
    X(Bool,          BOOL,           "'bool'")       \
    X(Const,         CONST,          "'const'")      \
    X(Struct,        STRUCT,         "'struct'")     \
    X(Enum,          ENUM,           "'enum'")       \
    X(Fn,            FN,             "'fn'")         \
    X(Return,        RETURN,         "'return'")     \
    X(When,          WHEN,           "'when'")       \
    X(Loop,          LOOP,           "'loop'")       \
    X(Break,         BREAK,          "'break'")      \
    X(Continue,      CONTINUE,       "'continue'")   \
    X(Import,        IMPORT,         "'import'")     \
    X(Export,        EXPORT,         "'export'")     \
    X(New,           NEW,            "'new'")        \
    X(Delete,        DELETE,         "'delete'")     \
    X(In,            IN,             "'in'")         \
    X(Out,           OUT,            "'out'")        \
    X(Err,           ERR,            "'err'")        \
    X(True,          TRUE,           "'true'")       \
    X(False,         FALSE,          "'false'")      \
    X(Null,          NULL,           "'null'")       \
    X(Underscore,    UNDERSCORE,     "'_'")          \
    X(LParen,        LPAREN,         "'('")          \
    X(RParen,        RPAREN,         "')'")          \
    X(LBracket,      LBRACKET,       "'['")          \
    X(RBracket,      RBRACKET,       "']'")          \
    X(LBrace,        LBRACE,         "'{'")          \
    X(RBrace,        RBRACE,         "'}'")          \
    X(Comma,         COMMA,          "','")          \
    X(Semicolon,     SEMICOLON,      "';'")          \
    X(Colon,         COLON,          "':'")          \
    X(Dot,           DOT,            "'.'")          \
    X(DotDot,        DOTDOT,         "'..'")         \
    X(FatArrow,      FAT_ARROW,      "'=>'")         \
    X(Arrow,         ARROW,          "'->'")         \
    X(At,            AT,             "'@'")          \
    X(Amp,           AMP,            "'&'")          \
    X(Bang,          BANG,           "'!'")          \
    X(Tilde,         TILDE,          "'~'")          \
    X(Plus,          PLUS,           "'+'")          \
    X(Minus,         MINUS,          "'-'")          \
    X(Star,          STAR,           "'*'")          \
    X(Slash,         SLASH,          "'/'")          \
    X(Percent,       PERCENT,        "'%'")          \
    X(Shl,           SHL,            "'<<'")         \
    X(Shr,           SHR,            "'>>'")         \
    X(Pipe,          PIPE,           "'|'")          \
    X(Caret,         CARET,          "'^'")          \
    X(Lt,            LT,             "'<'")          \
    X(Le,            LE,             "'<='")         \
    X(Gt,            GT,             "'>'")          \
    X(Ge,            GE,             "'>='")         \
    X(Eq,            EQ,             "'=='")         \
    X(Ne,            NE,             "'!='")         \
    X(AndAnd,        AND_AND,        "'&&'")         \
    X(PipePipe,      PIPE_PIPE,      "'||'")         \
    X(Assign,        ASSIGN,         "'='")          \
    X(PlusAssign,    PLUS_ASSIGN,    "'+='")         \
    X(MinusAssign,   MINUS_ASSIGN,   "'-='")         \
    X(StarAssign,    STAR_ASSIGN,    "'*='")         \
    X(SlashAssign,   SLASH_ASSIGN,   "'/='")         \
    X(PercentAssign, PERCENT_ASSIGN, "'%='")         \
    X(AmpAssign,     AMP_ASSIGN,     "'&='")         \
    X(PipeAssign,    PIPE_ASSIGN,    "'|='")         \
    X(CaretAssign,   CARET_ASSIGN,   "'^='")         \
    X(ShlAssign,     SHL_ASSIGN,     "'<<='")        \
    X(ShrAssign,     SHR_ASSIGN,     "'>>='")        \
    X(Inc,           INC,            "'++'")         \
    X(Dec,           DEC,            "'--'")

enum class TokenKind {
    #define X(kind, name, desc) kind,
        LUMA_TOKENS(X)
    #undef X
};

struct Token {
    TokenKind kind = TokenKind::Eof;
    std::string_view text;  // into the source text; empty for Eof
    int line = 0, col = 0;  // 1-based; col counts bytes
};

// "TOK_SEMICOLON", for -d tokens.
std::string_view token_name(TokenKind kind);

// "';'", "'fn'", "identifier", "end of file".
std::string_view token_desc(TokenKind kind);

}  // namespace luma
