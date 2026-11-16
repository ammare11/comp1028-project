#include <stdio.h>
#include <stdlib.h>
#include "index.h"

int main(void) {
    Index *index = create_index();
    if (index == NULL) {
        printf("FAIL: create_index returned NULL\n");
        return 1;
    }


    printf("terms is NULL:   %s\n", index->terms == NULL ? "yes" : "no");
    printf("term_count:      %d\n", index->term_count);
    printf("posting_count:   %d\n", index->posting_count);
    printf("find apple:      %s\n", find_term(index, "apple") == NULL ? "NULL" : "found");
    add_occurrence(index, "apple", 1);
    add_occurrence(index, "mango", 1);
    printf("term_count:      %d\n", index->term_count);
    printf("posting_count:   %d\n", index->posting_count);
    printf("first term:      %s\n", index->terms->word);
    printf("find apple:      %s\n", find_term(index, "apple") == NULL ? "NULL" : "found");


        
    add_occurrence(index, "banana", 2);
    add_occurrence(index, "orange", 2);
    add_occurrence(index, "banana", 2);   
    add_occurrence(index, "apple", 3);   
    add_occurrence(index, "banana", 3);
    add_occurrence(index, "apple", 3);    
    add_occurrence(index, "orange", 3);

    printf("term_count:      %d\n", index->term_count);
    printf("posting_count:   %d\n", index->posting_count);

   
    Posting *current = get_postings(index, "apple");
    printf("apple:          ");
    while (current != NULL) {
        printf(" doc%d(%d)", current->document_id, current->frequency);
        current = current->next;
    }
    printf("\n");

        printf("kiwi:            %s\n", get_postings(index, "kiwi") == NULL ? "NULL" : "found");

    print_index_statistics(index);


    free_index(index); 
    return 0;
}
