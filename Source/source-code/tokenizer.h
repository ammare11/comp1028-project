#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>

void normalize_text(char *text);

size_t tokenize(char *text, char *tokens[], size_t max_tokens);

size_t count_tokens(const char *text);

// For pinyin,chinese and english tokenization
int tokenize_multilingual(
    const char *text,
    char ***out_tokens,
    size_t *out_count
);

void free_tokens(char **tokens, size_t count);

#endif