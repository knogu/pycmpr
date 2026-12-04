#pragma once

#include <stdbool.h>
#include <stdlib.h>

typedef struct Type Type;

typedef enum {
    TK_RESERVED, // Keywords or punctuators
    TK_ID,
    TK_NUM, // Integer literals
    TK_EOF,
    TK_INDENT,
    TK_DEDENT,
} TokenKind;

typedef struct Token Token;
struct Token {
    TokenKind kind;
    Token *next;
    int val; // If kind is TK_NUM, its value
    char *str; // Token string
    int len;
    int indent_cnt;
};

Token *token;
char *user_input;


void error(char *fmt, ...);
void error_at(char *loc, char *fmt, ...);
void error_tok(Token *tok, char *fmt, ...);
Token *tokenize();
int expect_number();
void expect_indent();
Token *consume_indent();
Token *consume_dedent();
bool at_eof();
Token *consume(char *op);
Token *consume_id();
char *expect_id();
bool next_is_id_def();
void expect(char *op);

typedef struct Var Var;
struct Var {
    char *name;
    Type *ty;
    int offset;
};

typedef struct VarList VarList;
struct VarList {
    VarList *next;
    Var *var;
};

typedef enum {
    ND_ADD,
    ND_SUB,
    ND_MUL,
    ND_DIV,
    ND_EQ,
    ND_NE,
    ND_LT,
    ND_LE,
    ND_ASSIGN,
    ND_RETURN,
    ND_IF,
    ND_WHILE,
    ND_BLOCK,
    ND_FUNCALL,
    ND_EXPR_STMT,
    ND_VAR,
    ND_NUM,
} NodeKind;

typedef struct Node Node;
struct Node {
    NodeKind kind;
    Node *next;
    Type *ty;
    Token *tok;

    Node *lhs;
    Node *rhs;

    Node *cond; // if or while
    Node *then; // if
    Node *els; // if

    Node *body; // block

    char *func_name;
    Node *args;

    Var *var;
    int val;
};

typedef struct Function Function;
struct Function {
    Function *next;
    char *name;
    VarList *params;

    Node *node;
    VarList *locals;
    int stack_size;
};

Function *program();

void codegen(Function *prog);

typedef enum {TY_INT, TY_PTR} TypeKind;

struct Type {
    TypeKind kind;
    Type *base;
};

void add_type(Function *prog);

Type *int_type();
