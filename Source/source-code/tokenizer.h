#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>

void normalize_text(char *text);
size_t tokenize(char *text, char *tokens[], size_t max_tokens);

#endif