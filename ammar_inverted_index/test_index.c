#include <stdio.h>
#include <stdlib.h>
#include "index.h"

int main(void) {
    Index *index = create_index();
    if (index == NULL) {
        printf("FAIL: create_index returned NULL\n");
        return 1;
    }

    // an empty index should have no terms and zero counts
    printf("terms is NULL:   %s\n", index->terms == NULL ? "yes" : "no");
    printf("term_count:      %d\n", index->term_count);
    printf("posting_count:   %d\n", index->posting_count);
        // an empty index should not find any word
    printf("find apple:      %s\n", find_term(index, "apple") == NULL ? "NULL" : "found");
    add_occurrence(index, "apple", 1);
    add_occurrence(index, "mango", 1);

    printf("term_count:      %d\n", index->term_count);
    printf("posting_count:   %d\n", index->posting_count);
    printf("first term:      %s\n", index->terms->word);
    printf("find apple:      %s\n", find_term(index, "apple") == NULL ? "NULL" : "found");


    free(index);    // for now. Later we'll use free_index
    return 0;
}
