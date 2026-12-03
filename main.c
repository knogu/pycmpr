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
    Function *prog = program();

    for (Function *fn = prog; fn; fn = fn->next) {
        int offset = 0;

        for (Var *var = prog->locals; var; var = var->next) {
            offset += 8;
            var->offset = offset;
        }
        fn->stack_size = offset;
    }

    codegen(prog);
    return 0;
}
