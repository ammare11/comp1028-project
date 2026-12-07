#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source-code/tokenizer.h"

// check if tokenizer produces correct words
static void check_tokens(
    const char *input,
    const char *expected[],
    size_t expected_count
) {
    char **tokens = NULL;
    size_t count = 0;

    assert(tokenize_multilingual(input, &tokens, &count) == 1);
    assert(count == expected_count);

    for (size_t i = 0; i < count; i++) {
        assert(strcmp(tokens[i], expected[i]) == 0);
    }

    free_tokens(tokens, count);
}

int main(void) {

    // chinese segmentation
    const char *test1[] = {
        "我", "喜欢", "编程"
    };

    check_tokens("我喜欢编程", test1, 3);

    // longest dictionary matching
    const char *test2[] = {
        "你好", "世界"
    };

    check_tokens("你好世界", test2, 2);

    // testing chiense, english and pinyin
    const char *test3[] = {
        "hello", "nǐ", "hǎo",
        "中文", "我", "喜欢", "编程"
    };

    check_tokens(
        "HELLO，NǏ HǍO！中文 我喜欢编程",
        test3,
        7
    );

    // english normalization
    const char *test4[] = {
        "jeremy", "jeremy", "testing", "test"
    };

    check_tokens(
        "Jeremy JEREMY testing, TEST!",
        test4,
        4
    );

    // testing unknown chinese words
    const char *test5[] = {
        "测", "验"
    };

    check_tokens("测验", test5, 2);

    // punctuation only input
    check_tokens("!!!，。", NULL, 0);

    // testing empty input
    check_tokens("", NULL, 0);

    // testing large input with 3000 Chinese tokens
    const char *pattern = "我喜欢编程 ";

    size_t pattern_bytes = strlen(pattern);
    size_t repetitions = 1000;

    char *large_text = malloc(
        pattern_bytes * repetitions + 1
    );

    assert(large_text != NULL);

    for (size_t i = 0; i < repetitions; i++) {
        memcpy(
            large_text + i * pattern_bytes,
            pattern,
            pattern_bytes
        );
    }

    large_text[pattern_bytes * repetitions] = '\0';

    char **large_tokens = NULL;
    size_t large_count = 0;

    assert(tokenize_multilingual(
        large_text,
        &large_tokens,
        &large_count
    ) == 1);

    assert(large_count == 3000);

    for (size_t i = 0; i < large_count; i += 3) {
        assert(strcmp(large_tokens[i], "我") == 0);
        assert(strcmp(large_tokens[i + 1], "喜欢") == 0);
        assert(strcmp(large_tokens[i + 2], "编程") == 0);
    }

    free_tokens(large_tokens, large_count);
    free(large_text);

    printf("All Chinese tokenizer tests passed!\n");

    
    const char *demo = "HELLO，NǏ HǍO！我喜欢编程";

    char **demo_tokens = NULL;
    size_t demo_count = 0;

    if (tokenize_multilingual(
            demo,
            &demo_tokens,
            &demo_count
        ) == 1) {

        printf("\nInput: %s\n", demo);
        printf("Tokenizer result:\n");

        for (size_t i = 0; i < demo_count; i++) {
            printf("Token %zu: %s\n", i + 1, demo_tokens[i]);
        }

        printf("Total tokens: %zu\n", demo_count);

        free_tokens(demo_tokens, demo_count);
    }

    return 0;
}
