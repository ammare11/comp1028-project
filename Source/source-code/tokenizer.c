
#include <ctype.h>
#include <stddef.h>
#include "tokenizer.h"

void normalize_text(char *text) {
    if (text == NULL) {
        return;
    }

    int i = 0;

    while (text[i] != '\0') {
        unsigned char c = (unsigned char)text[i];

        if (isalnum(c)) {
            text[i] = (char)tolower(c);
        } else {
            text[i] = ' ';
        }

        i++;
    }
}
