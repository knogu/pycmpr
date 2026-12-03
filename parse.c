#include <string.h>

#include "common.h"

Function *function();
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

Node *new_node(NodeKind kind) {
    Node *node = calloc(1, sizeof(Node));
    node->kind = kind;
    return node;
}

Node *new_var(Var *var) {
    Node *node = new_node(ND_VAR);
    node->var = var;
    return node;
}

Var *push_var(char *name) {
    Var *var = calloc(1, sizeof(Var));
    var->name = name;

    VarList *vl = calloc(1, sizeof(VarList));
    vl->var = var;
    vl->next = locals;
    locals = vl;
    return var;
}

Node *new_binary(NodeKind kind, Node *lhs, Node *rhs) {
    Node *node = new_node(kind);
    node->lhs = lhs;
    node->rhs = rhs;
    return node;
}

Node *new_unary(NodeKind kind, Node *expr) {
    Node *node = new_node(kind);
    node->lhs = expr;
    return node;
}

Node *new_num(int val) {
    Node *node = new_node(ND_NUM);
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

VarList *read_func_params() {
    if (consume(")")) {
        return NULL;
    }

    VarList *head = calloc(1, sizeof(VarList));
    head->var = push_var(expect_id());
    VarList *cur = head;

    while (!consume(")")) {
        expect(",");
        cur->next = calloc(1, sizeof(VarList));
        cur->next->var = push_var(expect_id());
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

// stmt = expr "\n"
//      | "return" expr \n
Node *stmt() {
    if (consume("return")) {
        Node *node = new_unary(ND_RETURN, expr());
        expect("\n");
        return node;
    }

    if (consume("if")) {
        Node *node = new_node(ND_IF);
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

    if (consume("while")) {
        Node *node = new_node(ND_WHILE);
        node->cond = expr();
        expect(":");
        expect("\n");
        // expect_indent();
        node->then = stmt();
        // consume_dedent();
        return node;
    }

    if (consume_indent()) {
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

        Node *node = new_node(ND_BLOCK);
        node->body = head.next;
        return node;
    }

    Node *node = new_unary(ND_EXPR_STMT, expr());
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
    if (consume("=")) {
        node = new_binary(ND_ASSIGN, node, assign());
    }
    return node;
}

Node *equality() {
    Node *node = relational();

    for (;;) {
        if (consume("==")) {
            node = new_binary(ND_EQ, node, relational());
        } else if (consume("!=")) {
            node = new_binary(ND_NE, node, relational());
        } else {
            return node;
        }
    }
}

Node *relational() {
    Node *node = add();

    for (;;) {
        if (consume("<")) {
            node = new_binary(ND_LT, node, add());
        } else if (consume("<=")) {
            node = new_binary(ND_LE, node, add());
        } else if (consume(">")) {
            node = new_binary(ND_LT, add(), node);
        } else if (consume(">=")) {
            node = new_binary(ND_LE, add(), node);
        } else {
            return node;
        }
    }
}

Node *add() {
    Node *node = mul();

    for (;;) {
        if (consume("+")) {
            node = new_binary(ND_ADD, node, mul());
        } else if (consume("-")) {
            node = new_binary(ND_SUB, node, mul());
        } else {
            return node;
        }
    }
}

// mul = primary ("*" primary | "/" primary)*
Node *mul() {
    Node *node = primary();

    for (;;) {
        if (consume("*")) {
            node = new_binary(ND_MUL, node, primary());
        } else if (consume("/")) {
            node = new_binary(ND_DIV, node, primary());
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
            Node *node = new_node(ND_FUNCALL);
            node->func_name = strndup(tok->str, tok->len);
            node->args = func_args();
            return node;
        }

        Var *var = find_var(tok);
        if (!var) {
            var = push_var(strndup(tok->str, tok->len));
        }
        return new_var(var);
    }
    return new_num(expect_number());
}