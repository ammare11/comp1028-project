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

int load_chinese_dictionary(const char *filename);

void unload_chinese_dictionary(void);

int tokenize_multilingual_hybrid(
    const char *text,
    char ***out_tokens,
    size_t *out_count
);

int is_stop_word(const char *word);

#endif