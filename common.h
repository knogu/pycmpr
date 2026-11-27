#pragma once

#include <stdbool.h>

typedef enum {
    TK_RESERVED, // Keywords or punctuators
    TK_NUM, // Integer literals
    TK_EOF,
} TokenKind;

typedef struct Token Token;
struct Token {
    TokenKind kind;
    Token *next;
    int val; // If kind is TK_NUM, its value
    char *str; // Token string
};

Token *token;
char *user_input;


void error(char *fmt, ...);
void error_at(char *loc, char *fmt, ...);
Token *tokenize();
int expect_number();
bool at_eof();
bool consume(char op);
void expect(char op);