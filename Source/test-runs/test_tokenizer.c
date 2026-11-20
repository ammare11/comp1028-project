#include <stdio.h>
#include "../source-code/tokenizer.h"

int main(void) {

    char text[] = "Hey, GUYS!! JEREMY-is-Testing?";

    char *tokens[100];

    size_t count = tokenize(text, tokens, 100);

    for (size_t i = 0; i < count; i++) {
        printf("Token %zu: %s\n", i + 1, tokens[i]);
    }

    printf("Total tokens: %zu\n", count);

    return 0;
}
