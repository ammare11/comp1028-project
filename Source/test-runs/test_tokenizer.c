#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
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


    printf("All 9 tokenizer test groups passed!\n");

    return 0;
}
