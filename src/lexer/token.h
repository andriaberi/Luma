#ifndef LUMA_TOKEN_H
#define LUMA_TOKEN_H

// X(name, how it reads in error messages)
#define TOKENS(X) \
    X(EOF,            "end of file")  \
    X(IDENT,          "identifier")   \
    X(INTEGER,        "integer")      \
    X(CHARACTER,      "character")    \
    X(STRING,         "string")       \
    X(INT,            "'int'")        \
    X(CHAR,           "'char'")       \
    X(BOOL,           "'bool'")       \
    X(CONST,          "'const'")      \
    X(STRUCT,         "'struct'")     \
    X(ENUM,           "'enum'")       \
    X(FN,             "'fn'")         \
    X(RETURN,         "'return'")     \
    X(WHEN,           "'when'")       \
    X(LOOP,           "'loop'")       \
    X(BREAK,          "'break'")      \
    X(CONTINUE,       "'continue'")   \
    X(IMPORT,         "'import'")     \
    X(EXPORT,         "'export'")     \
    X(NEW,            "'new'")        \
    X(DELETE,         "'delete'")     \
    X(IN,             "'in'")         \
    X(OUT,            "'out'")        \
    X(ERR,            "'err'")        \
    X(TRUE,           "'true'")       \
    X(FALSE,          "'false'")      \
    X(NULL,           "'null'")       \
    X(UNDERSCORE,     "'_'")          \
    X(LPAREN,         "'('")          \
    X(RPAREN,         "')'")          \
    X(LBRACKET,       "'['")          \
    X(RBRACKET,       "']'")          \
    X(LBRACE,         "'{'")          \
    X(RBRACE,         "'}'")          \
    X(COMMA,          "','")          \
    X(SEMICOLON,      "';'")          \
    X(COLON,          "':'")          \
    X(DOT,            "'.'")          \
    X(DOTDOT,         "'..'")         \
    X(FAT_ARROW,      "'=>'")         \
    X(ARROW,          "'->'")         \
    X(AT,             "'@'")          \
    X(AMP,            "'&'")          \
    X(BANG,           "'!'")          \
    X(TILDE,          "'~'")          \
    X(PLUS,           "'+'")          \
    X(MINUS,          "'-'")          \
    X(STAR,           "'*'")          \
    X(SLASH,          "'/'")          \
    X(PERCENT,        "'%'")          \
    X(SHL,            "'<<'")         \
    X(SHR,            "'>>'")         \
    X(PIPE,           "'|'")          \
    X(CARET,          "'^'")          \
    X(LT,             "'<'")          \
    X(LE,             "'<='")         \
    X(GT,             "'>'")          \
    X(GE,             "'>='")         \
    X(EQ,             "'=='")         \
    X(NE,             "'!='")         \
    X(AND_AND,        "'&&'")         \
    X(PIPE_PIPE,      "'||'")         \
    X(ASSIGN,         "'='")          \
    X(PLUS_ASSIGN,    "'+='")         \
    X(MINUS_ASSIGN,   "'-='")         \
    X(STAR_ASSIGN,    "'*='")         \
    X(SLASH_ASSIGN,   "'/='")         \
    X(PERCENT_ASSIGN, "'%='")         \
    X(AMP_ASSIGN,     "'&='")         \
    X(PIPE_ASSIGN,    "'|='")         \
    X(CARET_ASSIGN,   "'^='")         \
    X(SHL_ASSIGN,     "'<<='")        \
    X(SHR_ASSIGN,     "'>>='")        \
    X(INC,            "'++'")         \
    X(DEC,            "'--'")

typedef enum {
    #define X(name, desc) TOK_##name,
        TOKENS(X)
    #undef X
} TokenKind;

typedef struct {
    TokenKind kind;
    const char *start;  // into the source text, not '\0'-terminated
    int len;
    int line, col;      // 1-based; col counts bytes
} Token;

// "TOK_SEMICOLON", for -d tokens.
const char *token_name(TokenKind kind);

// "';'", "'fn'", "identifier", "end of file".
const char *token_desc(TokenKind kind);

#endif
