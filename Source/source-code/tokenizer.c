#include <ctype.h>
#include <stddef.h>
#include "tokenizer.h"

// Convert text to lowercase and replace separators with spaces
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

// Split normalized text into individual words
size_t tokenize(char *text, char *tokens[], size_t max_tokens) {

    if (text == NULL || tokens == NULL || max_tokens == 0) {
        return 0;
    }

    normalize_text(text);

    size_t count = 0;
    char *p = text;

    while (*p != '\0') {

        // Skip spaces between words
        while (*p == ' ') {
            p++;
        }

        if (*p == '\0') {
            break;
        }

        // Stop when the token array is full
        if (count >= max_tokens) {
            break;
        }

        // Store the beginning of the word
        tokens[count] = p;
        count++;

        // Move through the word
        while (*p != '\0' && *p != ' ') {
            p++;
        }

        // Mark the end of the word
        if (*p == ' ') {
            *p = '\0';
            p++;
        }
    }

    return count;
}


/* Count all words without modifying the original text */
size_t count_tokens(const char *text) {

    if (text == NULL) {
        return 0;
    }

    size_t count = 0;
    int inside_word = 0;

    for (size_t i = 0; text[i] != '\0'; i++) {

        unsigned char c = (unsigned char)text[i];

        if (isalnum(c)) {
            if (!inside_word) {
                count++;
                inside_word = 1;
            }
        } else {
            inside_word = 0;
        }
    }

    return count;
}

