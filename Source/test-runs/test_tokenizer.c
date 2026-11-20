
#include <stdio.h>
#include "../source-code/tokenizer.h"

int main(void) {
    char text[] = "Hey, GUYS!! JEREMY-is-Testing?";

    normalize_text(text);

    printf("Result: [%s]\n", text);

    return 0;
}
