
#include <ctype.h>
#include <stddef.h>
#include "tokenizer.h"

void normalize_text(char *text) {
    if (text == NULL) {
        return;
    }

    int i = 0;

    while (text[i] != '\0') {
        text[i] = (char)tolower((unsigned char)text[i]);
        i++;
    }
}
