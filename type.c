#include <stdlib.h>

#include "common.h"

Type *int_type() {
    Type *ty = calloc(1, sizeof(Type));
    ty->kind = TY_INT;
    return ty;
}

void visit(Node *node) {
    if (!node) {
        return;
    }

    visit(node->lhs);
    visit(node->rhs);
    visit(node->cond);
    visit(node->then);
    visit(node->els);

    for (Node *n = node->body; n; n = n->next) {
        visit(n);
    }
    for (Node *n = node->args; n; n = n->next) {
        visit(n);
    }

    switch (node->kind) {
        case ND_MUL:
        case ND_DIV:
        case ND_EQ:
        case ND_NE:
        case ND_LT:
        case ND_LE:
        case ND_FUNCALL:
        case ND_NUM:
            node->ty = int_type();
            return;
        case ND_VAR:
            node->ty = node->var->ty;
            return;
        case ND_ADD: // skip ptr for now
            node->ty = node->lhs->ty;
            return;
        case ND_SUB:
            node->ty = node->lhs->ty;
            return;
        case ND_ASSIGN:
            node->ty = node->lhs->ty;
            return;
    }
}

void add_type(Function *prog) {
    for (Function *fn = prog; fn; fn = fn->next) {
        for (Node *node = fn->node; node; node = node->next) {
            visit(node);
        }
    }
}