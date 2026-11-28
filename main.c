#include <stdio.h>

#include "common.h"

int main(int argc, char **argv) {
    char buffer[4096];
    size_t total_len = 0;
    int ch;

    while ((ch = getchar()) != EOF && total_len < sizeof(buffer) - 1) {
        buffer[total_len++] = (char)ch;
    }
    buffer[total_len] = '\0';

    user_input = buffer;
    token = tokenize();
    Node *node = program();

    printf(".intel_syntax noprefix\n");
    printf(".global main\n");
    printf("main:\n");

    // Prologue
    printf("  push rbp\n");
    printf("  mov rbp, rsp\n");
    printf("  sub rsp, 208\n");
    for (Node *n = node; n; n = n->next) {
        gen(n);
    }
    printf(".Lreturn:\n");
    printf("  mov rsp, rbp\n");
    printf("  pop rbp\n");
    printf("  ret\n");
    return 0;
}
