#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

void error(char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    exit(1);
}

void error_at(char *loc, char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    int pos = loc - user_input;
    fprintf(stderr, "%s\n", user_input);
    fprintf(stderr, "%*s", pos, ""); // print pos spaces.
    fprintf(stderr, "^ ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    exit(1);
}

bool consume(char *op) {
    if (token->kind != TK_RESERVED || strlen(op) != token->len || memcmp(token->str, op, token->len)) {
        return false;
    }
    token = token->next;
    return true;
}

Token *consume_id() {
    if (token->kind != TK_ID) {
        return NULL;
    }
    Token *t = token;
    token = token->next;
    return t;
}

char *expect_id() {
    if (token->kind != TK_ID) {
        error_at(token->str, "expected an identifier");
    }
    char *s = strndup(token->str, token->len);
    token = token->next;
    return s;
}

void expect(char *op) {
    if (token->kind != TK_RESERVED || strlen(op) != token->len || memcmp(token->str, op, token->len)) {
        error_at(token->str, "expected '%c'", op);
    }
    token = token->next;
}

bool consume_dedent() {
    if (token->kind != TK_DEDENT) {
        return false;
    }
    token = token->next;
    return true;
}

void expect_indent() {
    if (token->kind != TK_INDENT) {
        error_at(token->str, "expected indent");
    }
    token = token->next;
}

bool consume_indent() {
    if (token->kind != TK_INDENT) {
        return false;
    }
    token = token->next;
    return true;
}

int expect_number() {
    if (token->kind != TK_NUM) {
        error_at(token->str, "expected a number");
    }
    int val = token->val;
    token = token->next;
    return val;
}

bool at_eof() {
    return token->kind == TK_EOF;
}

Token *new_token(TokenKind kind, Token *cur, char *str, int len) {
    Token *tok = calloc(1, sizeof(Token));
    tok->kind = kind;
    tok->str = str;
    tok->len = len;
    cur->next = tok;
    return tok;
}

bool starts_with(char *p, char *q) {
    return memcmp(p, q, strlen(q)) == 0;
}

bool is_alpha(char c) {
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z');
}

bool is_alnum(char c) {
    return is_alpha(c) || ('0' <= c && c <= '9');
}

char *starts_with_reserved(char *p) {
    static char *kw[] = {"return", "if", "else", "while", "def"};

    for (int i = 0; i < sizeof(kw) / sizeof(*kw); i++) {
        int len = strlen(kw[i]);
        if (starts_with(p, kw[i]) && !is_alnum(p[len])) {
            return kw[i];
        }
    }

    static char *ops[] = {"==", "!=", "<=", ">="};

    for (int i = 0; i < sizeof(ops) / sizeof(*ops); i++) {
        if (starts_with(p, ops[i])) {
            return ops[i];
        }
    }

    return NULL;
}

Token *tokenize() {
    char *p = user_input;
    Token head;
    head.next = NULL;
    Token *cur = &head;

    int last_indent_cnt = 0;
    while (*p) {
        const bool newline = (cur) && (*(p-1) == '\n');
        if (newline && *p == ' ') {
            int indent_cnt = 0;
            while (*p == ' ') {
                indent_cnt++;
                p++;
            }
            if (indent_cnt % 4 != 0) {
                error_at(p, "incorrect space count at line head");
            }
            indent_cnt = indent_cnt / 4;
            if (indent_cnt > last_indent_cnt) {
                cur = new_token(TK_INDENT, cur, p, 1);
            } else if (indent_cnt < last_indent_cnt) {
                cur = new_token(TK_DEDENT, cur, p, 1);
            }
            last_indent_cnt = indent_cnt;
        } else if (newline) { // no space at line head. check dedent
            if (0 < last_indent_cnt) {
                cur = new_token(TK_DEDENT, cur, p, 1);
            }
            last_indent_cnt = 0;
        }

        if (*p == ' ') {
            p++;
            continue;
        }

        char *kw = starts_with_reserved(p);
        if (kw) {
            int len = strlen(kw);
            cur = new_token(TK_RESERVED, cur, p, len);
            p += len;
            continue;
        }

        if (strchr("+-*/()<>=:,", *p)) {
            cur = new_token(TK_RESERVED, cur, p++, 1);
            continue;
        }

        if (*p == '\n') {
            cur = new_token(TK_RESERVED, cur, p++, 1);
            continue;
        }

        if (is_alpha(*p)) {
            char *q = p;
            while (is_alnum(*p)) {
                p++;
            }
            cur = new_token(TK_ID, cur, q, p - q);
            continue;
        }

        if (isdigit(*p)) {
            cur = new_token(TK_NUM, cur, p, 0);
            char *q = p;
            cur->val = strtol(p, &p, 10);
            cur->len = p - q;
            continue;
        }

        error_at(p, "invalid token");
    }

    new_token(TK_EOF, cur, p, 0);
    return head.next;
}
