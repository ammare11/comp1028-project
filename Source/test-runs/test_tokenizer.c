#include <stdio.h>
#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../source-code/tokenizer.h"


int main(void) {

    char *tokens[100];
    size_t count;

    // Test 1: Different capitalization
    char text1[] = "Jeremy JEREMY jeremy";
    count = tokenize(text1, tokens, 100);

    assert(count == 3);
    assert(strcmp(tokens[0], "jeremy") == 0);
    assert(strcmp(tokens[1], "jeremy") == 0);
    assert(strcmp(tokens[2], "jeremy") == 0);

    // Test 2: Similar-looking words
    char text2[] = "test test testing TESTING";
    count = tokenize(text2, tokens, 100);

    assert(count == 4);
    assert(strcmp(tokens[0], "test") == 0);
    assert(strcmp(tokens[1], "test") == 0);
    assert(strcmp(tokens[2], "testing") == 0);
    assert(strcmp(tokens[3], "testing") == 0);

    // Test 3: Words joined together
    char text3[] = "Jeremy JEREMYjeremy Jeremy123";
    count = tokenize(text3, tokens, 100);

    assert(count == 3);
    assert(strcmp(tokens[0], "jeremy") == 0);
    assert(strcmp(tokens[1], "jeremyjeremy") == 0);
    assert(strcmp(tokens[2], "jeremy123") == 0);

    // Test 4: Punctuation between words
    char text4[] = "Jeremy,TEST!!testing?JEREMY";
    count = tokenize(text4, tokens, 100);

    assert(count == 4);
    assert(strcmp(tokens[0], "jeremy") == 0);
    assert(strcmp(tokens[1], "test") == 0);
    assert(strcmp(tokens[2], "testing") == 0);
    assert(strcmp(tokens[3], "jeremy") == 0);

    // Test 5: Multiple spaces
    char text5[] = "   Jeremy     test   testing  ";
    count = tokenize(text5, tokens, 100);

    assert(count == 3);
    assert(strcmp(tokens[0], "jeremy") == 0);
    assert(strcmp(tokens[1], "test") == 0);
    assert(strcmp(tokens[2], "testing") == 0);

    // Test 6: Empty string and punctuation
    char text6[] = "!!! ??? ---";
    count = tokenize(text6, tokens, 100);
    assert(count == 0);

    char text7[] = "";
    count = tokenize(text7, tokens, 100);
    assert(count == 0);

    // Test 7: Maximum token capacity
    char text8[] = "Jeremy test testing";
    count = tokenize(text8, tokens, 2);

    assert(count == 2);
    assert(strcmp(tokens[0], "jeremy") == 0);
    assert(strcmp(tokens[1], "test") == 0);
    

    // Test 8: Document length counting
    char document[] = "Jeremy JEREMY test testing test";

    assert(count_tokens(document) == 5);
    assert(count_tokens("test test testing") == 3);
    assert(count_tokens("!!! ???") == 0);
    assert(count_tokens("") == 0);
    assert(count_tokens(NULL) == 0);


    // Test 9: Process a document containing 1000 words
    char large_text[5001];

    // Generate 1000 copies of "test "
    for (size_t i = 0; i < 1000; i++) {
        strcpy(large_text + i * 5, "test ");
    }

    // Count the words before tokenization
    size_t total = count_tokens(large_text);
    assert(total == 1000);

    // Allocate enough space for all token pointers
    char **large_tokens = malloc(total * sizeof *large_tokens);

    if (large_tokens == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }

    // Extract all 1000 tokens
    size_t extracted = tokenize(large_text, large_tokens, total);

    assert(extracted == 1000);

    // Verify every token
    for (size_t i = 0; i < extracted; i++) {
        assert(strcmp(large_tokens[i], "test") == 0);
    }

    printf("Large document test passed: %zu tokens\n", extracted);

    // Free the allocated token array
    free(large_tokens);



    // Test 10: Process a document containing 10000 tokens
    const size_t target = 10000;

    // Allocate enough memory for the document text
    char *big_text = malloc(target * 8 + 1);

    if (big_text == NULL) {
        printf("Text memory allocation failed!\n");
        return 1;
    }

    // Generate alternating words: Jeremy TESTING
    char *p = big_text;

    for (size_t i = 0; i < target; i++) {
        const char *word = (i % 2 == 0) ? "Jeremy " : "TESTING ";

        size_t length = strlen(word);
        memcpy(p, word, length);
        p += length;
    }

    *p = '\0';

    // Count the words
    size_t total_10k = count_tokens(big_text);
    assert(total_10k == 10000);

    // Allocate enough token pointers
    char **tokens_10k = malloc(total_10k * sizeof *tokens_10k);

    if (tokens_10k == NULL) {
        free(big_text);
        printf("Token memory allocation failed!\n");
        return 1;
    }

    // Tokenize the entire document
    size_t extracted_10k = tokenize(big_text, tokens_10k, total_10k);

    assert(extracted_10k == 10000);

    // Verify every token
    for (size_t i = 0; i < extracted_10k; i++) {
        if (i % 2 == 0) {
            assert(strcmp(tokens_10k[i], "jeremy") == 0);
        } else {
            assert(strcmp(tokens_10k[i], "testing") == 0);
        }
    }

    printf("Large document test passed: %zu tokens\n", extracted_10k);

    // Release allocated memory
    free(tokens_10k);
    free(big_text);

    printf("All 10 tokenizer test groups passed!\n");

    return 0;
}
