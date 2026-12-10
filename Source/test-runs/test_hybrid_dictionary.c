#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source-code/tokenizer.h"

static int has(char **tokens, size_t n, const char *word) {
    for (size_t i=0;i<n;i++) if (strcmp(tokens[i],word)==0) return 1;
    return 0;
}

static void inspect(const char *text) {
    char **t=NULL; size_t n=0;
    assert(tokenize_multilingual_hybrid(text,&t,&n));
    printf("%s: ",text);
    for(size_t i=0;i<n;i++) printf("[%s] ",t[i]);
    puts("");
    free_tokens(t,n);
}

int main(void) {
    assert(load_chinese_dictionary("Source/data/chinese_words.txt"));
    char **t=NULL; size_t n=0;

    assert(tokenize_multilingual_hybrid("我喜欢编程",&t,&n));
    assert(has(t,n,"我") && has(t,n,"喜欢") && has(t,n,"编程"));
    assert(has(t,n,"bg:我喜") && has(t,n,"bg:喜欢") &&
           has(t,n,"bg:欢编") && has(t,n,"bg:编程"));
    free_tokens(t,n);

    assert(tokenize_multilingual_hybrid("超导量子",&t,&n));
    assert(has(t,n,"bg:超导") && has(t,n,"bg:导量") &&
           has(t,n,"bg:量子"));
    free_tokens(t,n);

    assert(tokenize_multilingual_hybrid("HELLO, Python!",&t,&n));
    assert(n==2 && strcmp(t[0],"hello")==0 && strcmp(t[1],"python")==0);
    free_tokens(t,n);

    assert(tokenize_multilingual_hybrid("人工智能Python编程",&t,&n));
    assert(has(t,n,"人工智能") && has(t,n,"python") && has(t,n,"编程"));
    free_tokens(t,n);

    assert(tokenize_multilingual_hybrid("",&t,&n) && n==0);
    free_tokens(t,n);

    inspect("我喜欢编程");
    inspect("超导量子");
    inspect("人工智能Python编程");
    unload_chinese_dictionary();
    puts("Hybrid dictionary + bigram tests passed.");
    return 0;
}
