#include <string.h>

#include "common.h"

Function *function();
Node *declaration();
Node *stmt();
Node *expr();
Node *assign();
Node *equality();
Node *relational();
Node *add();
Node *mul();
Node *primary();

VarList *locals;

Var *find_var(Token *tok) {
    for (VarList *vl = locals; vl; vl = vl->next) {
        Var *var = vl->var;
        if (strlen(var->name) == tok->len && !memcmp(tok->str, var->name, tok->len)) {
            return var;
        }
    }
    return NULL;
}

Node *new_node(NodeKind kind, Token *tok) {
    Node *node = calloc(1, sizeof(Node));
    node->kind = kind;
    node->tok = tok;
    return node;
}

Node *new_var(Var *var, Token *tok) {
    Node *node = new_node(ND_VAR, tok);
    node->var = var;
    return node;
}

Var *push_var(char *name, Type *ty) {
    Var *var = calloc(1, sizeof(Var));
    var->name = name;
    var->ty = ty;

    VarList *vl = calloc(1, sizeof(VarList));
    vl->var = var;
    vl->next = locals;
    locals = vl;
    return var;
}

Node *new_binary(NodeKind kind, Node *lhs, Node *rhs, Token *tok) {
    Node *node = new_node(kind, tok);
    node->lhs = lhs;
    node->rhs = rhs;
    return node;
}

Node *new_unary(NodeKind kind, Node *expr, Token *tok) {
    Node *node = new_node(kind, tok);
    node->lhs = expr;
    return node;
}

Node *new_num(int val, Token *tok) {
    Node *node = new_node(ND_NUM, tok);
    node->val = val;
    return node;
}

// program = stmt*
Function *program() {
    Function head;
    head.next = NULL;
    Function *cur = &head;

    while (!at_eof()) {
        while (consume("\n")) {}
        if (at_eof()) {
            break;
        }
        cur->next = function();
        cur = cur->next;
        while (consume("\n")) {}
    }
    return head.next;
}

Type *basetype() {
    expect("int");
    Type *ty = int_type();
    return ty; // no ptr support for now
}

VarList *read_func_param() {
    VarList *vl = calloc(1, sizeof(VarList));
    char* param_name = expect_id();
    expect(":");
    Type *ty = basetype();
    vl->var = push_var(param_name, ty);
    return vl;
}

VarList *read_func_params() {
    if (consume(")")) {
        return NULL;
    }

    VarList *head = read_func_param();
    VarList *cur = head;

    while (!consume(")")) {
        expect(",");
        cur->next = read_func_param();
        cur = cur->next;
    }

    return head;
}

// function = def ident "(" params? ")" ":" \n indent stmt* dedent
// params = id ("," id)*
Function *function() {
    locals = NULL;

    Function *fn = calloc(1, sizeof(Function));

    expect("def");
    char *name = expect_id();
    expect("(");
    fn->params = read_func_params();
    expect("-");
    expect(">");
    basetype();
    expect(":");
    expect("\n");
    expect_indent();

    Node head;
    head.next = NULL;
    Node *cur = &head;

    while (!consume_dedent() && !at_eof()) {
        cur->next = stmt();
        while (consume("\n")) {} // to handle newlines in method body
        cur = cur->next;
    }

    fn->name = name;
    fn->node = head.next;
    fn->locals = locals;
    return fn;
}

Node *declaration() {
    Token *tok = token;
    char *name = expect_id();
    expect(":");
    Type *ty = basetype();
    Var *var = push_var(name, ty);
    expect("=");
    Node *lhs = new_var(var, tok);
    Node *rhs = expr();
    expect("\n");
    Node *node = new_binary(ND_ASSIGN, lhs, rhs, tok);
    return new_unary(ND_EXPR_STMT, node, tok);
}

// stmt = expr "\n"
//      | "return" expr \n
Node *stmt() {
    Token *tok;
    if (tok = consume("return")) {
        Node *node = new_unary(ND_RETURN, expr(), tok);
        expect("\n");
        return node;
    }

    if (tok = consume("if")) {
        Node *node = new_node(ND_IF, tok);
        node->cond = expr();
        expect(":");
        expect("\n");
        // expect_indent();
        node->then = stmt();
        // consume_dedent();
        if (consume("else")) {
            expect(":");
            expect("\n");
            // expect_indent();
            node->els = stmt();
            // consume_dedent();
        }
        return node;
    }

    if (tok = consume("while")) {
        Node *node = new_node(ND_WHILE, tok);
        node->cond = expr();
        expect(":");
        expect("\n");
        // expect_indent();
        node->then = stmt();
        // consume_dedent();
        return node;
    }

    if (tok = consume_indent()) {
        Node head;
        head.next = NULL;
        Node *cur = &head;

        // !at_eof is to allow block (at eof) finishing without dedent
        // if this won't be good in the future, remove it and force input to finish with dedent
        // (e.g., by putting unreachable statement)
        while (!consume_dedent() && !at_eof()) {
            cur->next = stmt();
            cur = cur->next;
        }

        Node *node = new_node(ND_BLOCK, tok);
        node->body = head.next;
        return node;
    }

    if (next_is_id_def()) {
        return declaration();
    }

    Node *node = new_unary(ND_EXPR_STMT, expr(), tok);
    expect("\n");
    return node;
}

// expr = mul ("+" mul | "-" mul)*
Node *expr() {
    return assign();
}

// assign = equality ("=" assign)?
Node *assign() {
    Node *node = equality();
    Token *tok;
    if (tok = consume("=")) {
        node = new_binary(ND_ASSIGN, node, assign(), tok);
    }
    return node;
}

Node *equality() {
    Node *node = relational();
    Token *tok;

    for (;;) {
        if (tok = consume("==")) {
            node = new_binary(ND_EQ, node, relational(), tok);
        } else if (tok = consume("!=")) {
            node = new_binary(ND_NE, node, relational(), tok);
        } else {
            return node;
        }
    }
}

Node *relational() {
    Node *node = add();
    Token *tok;

    for (;;) {
        if (tok = consume("<")) {
            node = new_binary(ND_LT, node, add(), tok);
        } else if (tok = consume("<=")) {
            node = new_binary(ND_LE, node, add(), tok);
        } else if (tok = consume(">")) {
            node = new_binary(ND_LT, add(), node, tok);
        } else if (tok = consume(">=")) {
            node = new_binary(ND_LE, add(), node, tok);
        } else {
            return node;
        }
    }
}

Node *add() {
    Node *node = mul();
    Token *tok;

    for (;;) {
        if (tok = consume("+")) {
            node = new_binary(ND_ADD, node, mul(), tok);
        } else if (tok = consume("-")) {
            node = new_binary(ND_SUB, node, mul(), tok);
        } else {
            return node;
        }
    }
}

// mul = primary ("*" primary | "/" primary)*
Node *mul() {
    Node *node = primary();
    Token *tok;

    for (;;) {
        if (tok = consume("*")) {
            node = new_binary(ND_MUL, node, primary(), tok);
        } else if (tok = consume("/")) {
            node = new_binary(ND_DIV, node, primary(), tok);
        } else {
            return node;
        }
    }
}

// func-args = "(" (assign ("," assign)*)? ")"
Node *func_args() {
    if (consume(")")) {
        return NULL;
    }

    Node *head = assign();
    Node *cur = head;
    while (consume(",")) {
        cur->next = assign();
        cur = cur->next;
    }
    expect(")");
    return head;
}

// primary = "(" expr ")" | ident func-args? | num
Node *primary() {
    if (consume("(")) {
        Node *node = expr();
        expect(")");
        return node;
    }

    Token *tok = consume_id();
    if (tok) {
        if (consume("(")) {
            Node *node = new_node(ND_FUNCALL, tok);
            node->func_name = strndup(tok->str, tok->len);
            node->args = func_args();
            return node;
        }

        Var *var = find_var(tok);
        if (!var) {
            error_tok(tok, "undefined variable");
        }
        return new_var(var, tok);
    }
    return new_num(expect_number(), tok);
}