#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    // a bunch of test with bunch of scenrarios to prove that the program works
    //test 2 this checks the same word many times in one document
    Index *a = create_index();
    for (int i = 0; i < 5; i++) {
        add_occurrence(a, "cat", 1);
    }
    printf("\ntest 2: cat 5 times in doc1\n");
    printf("term_count:    %d (expected 1)\n", a->term_count);
    printf("posting_count: %d (expected 1)\n", a->posting_count);
    printf("frequency:     %d (expected 5)\n", get_postings(a, "cat")->frequency);
    free_index(a);

    //test 3 this checks the same word in different documents
    Index *b = create_index();
    for (int i = 1; i <= 5; i++) {
        add_occurrence(b, "dog", i);
    }
    printf("\ntest 3: dog once in doc1 to doc5\n");
    printf("term_count:    %d (expected 1)\n", b->term_count);
    printf("posting_count: %d (expected 5)\n", b->posting_count);

    Posting *d = get_postings(b, "dog");
    printf("dog:          ");
    while (d != NULL) {
        printf(" doc%d(%d)", d->document_id, d->frequency);
        d = d->next;
    }
    printf("   (expected doc1(1) doc2(1) doc3(1) doc4(1) doc5(1))\n");
    free_index(b);

    //test 4 this checks an empty index
    Index *e = create_index();
    printf("\ntest 4: empty index\n");
    print_index_statistics(e);
    printf("find cat:      %s (expected NULL)\n", get_postings(e, "cat") == NULL ? "NULL" : "found");
    free_index(e);
    printf("free_index on empty index: OK\n");

    //test 5 this checks if member 1 reuses the same buffer for every word
    Index *f = create_index();
    char buffer[50];
    strcpy(buffer, "apple");
    add_occurrence(f, buffer, 1);
    strcpy(buffer, "mango");//this writes the next word over the old one
    add_occurrence(f, buffer, 1);
    printf("\ntest 5: same buffer reused\n");
    printf("term_count:    %d (expected 2)\n", f->term_count);
    printf("first term:    %s (expected mango)\n", f->terms->word);
    printf("second term:   %s (expected apple)\n", f->terms->next->word);
    printf("find apple:    %s (expected found)\n", get_postings(f, "apple") == NULL ? "NULL" : "found");
    free_index(f);

        //test 6 this checks that save_index and load_index give back the same index
    Index *s = create_index();
    add_occurrence(s, "apple", 1);
    add_occurrence(s, "mango", 1);
    add_occurrence(s, "apple", 3);
    add_occurrence(s, "apple", 3);
    printf("\ntest 6: save and load\n");
    printf("save:          %d (expected 1)\n", save_index(s, "test_saved_index.txt"));
    free_index(s);

    Index *l = load_index("test_saved_index.txt");
    printf("load:          %s (expected found)\n", l == NULL ? "NULL" : "found");
    printf("term_count:    %d (expected 2)\n", l->term_count);
    printf("posting_count: %d (expected 3)\n", l->posting_count);
    Posting *q = get_postings(l, "apple");
    printf("apple:        ");
    while (q != NULL) {
        printf(" doc%d(%d)", q->document_id, q->frequency);
        q = q->next;
    }
    printf("   (expected doc1(1) doc3(2))\n");
    free_index(l);
    printf("missing file:  %s (expected NULL)\n", load_index("no_such_file.txt") == NULL ? "NULL" : "found");
    return 0;
}
