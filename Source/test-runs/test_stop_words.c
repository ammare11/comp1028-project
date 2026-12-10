
#include <stdio.h>
#include <assert.h>
#include "../source-code/tokenizer.h"

int main(void) {

    assert(is_stop_word("the") == 1);
    assert(is_stop_word("and") == 1);
    assert(is_stop_word("is") == 1);
    assert(is_stop_word("football") == 0);
    assert(is_stop_word("programming") == 0);
    assert(is_stop_word("") == 0);
    assert(is_stop_word(NULL) == 0);

    printf("All stop-word tests passed!\n");

    return 0;
}
