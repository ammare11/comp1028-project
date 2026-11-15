#include <stdio.h>
#include "../source-code/tokenizer.h"

int main(void) {
    char text[] = "IM JEREMY TESTING";

    normalize_text(text);

    printf("Result: %s\n", text);

    return 0;
}
