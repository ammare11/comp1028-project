#include <stdio.h>     
#include <stdlib.h>    
#include <string.h>     
#include "index.h"
// helper functions that can only be accesed inside the file 
char *copy_word(const char *word) {
    char *copy = malloc(strlen(word) + 1);   
    if (copy == NULL) {
        return NULL;
    }
    strcpy(copy, word);                      
    return copy;
}
Posting *create_posting(int document_id) {
    Posting *p = malloc(sizeof(Posting));
    if (p == NULL) {
        return NULL;
    }
    p->document_id = document_id;
    p->frequency = 1;                       
    p->next = NULL;                         
    return p;
}
Term *create_term(const char *word) {
    Term *t = malloc(sizeof(Term));
    if (t == NULL) {
        return NULL;
    }
    t->word = copy_word(word);
    if (t->word == NULL) {                  
        free(t);                            
        return NULL;
    }
    t->postings = NULL;                      
    t->next = NULL;                         
    return t;
}

Index *create_index(void) {
     Index *b = malloc(sizeof(Index));
    if (b == NULL) {
        return NULL;
    }
    b->terms= NULL;
    b->term_count = 0;
    b->posting_count = 0;
    return b;
}
//main functions that could be acceased from outside
Term *find_term(const Index *index, const char *word) {
    Term *current = index->terms;
    while (current != NULL) {
        if (strcmp(current->word, word) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}
void add_occurrence(Index *index, const char *word, int document_id){
   Term *t = find_term(index, word);

    if (t == NULL) {
        // the word is new: make a term for it
        t = create_term(word);
        if (t == NULL) {
            return;                    
        }

        

        t->next = index->terms;     
        index->terms = t;  
        index->term_count++;

        // give it its first posting
        t->postings = create_posting(document_id);
        if (t->postings == NULL) {
            return;                    
        }
        index->posting_count++;
        return;
    }


}