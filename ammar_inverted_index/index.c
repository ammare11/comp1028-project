#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"
// helper functions that can only be accesed inside the file
char *copy_word(const char *word) { //this makes it own copy of the word
    char *copy = malloc(strlen(word) + 1);
    if (copy == NULL) {
        return NULL;// if ter is no memory avaulabe
    }
    strcpy(copy, word);
    return copy;
}
Posting *create_posting(int document_id) {
    Posting *p = malloc(sizeof(Posting));
    if (p == NULL) {// creates a new posting or box if a new term is found
        return NULL;
    }
    p->document_id = document_id;
    p->frequency = 1;
    p->next = NULL;
    return p;
}
Term *create_term(const char *word) {
    Term *t = malloc(sizeof(Term));//if the term is not found in the files it creates it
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

Index *create_index(void) { //this creates the empty inverted index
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
void add_occurrence(Index *index, const char *word, int document_id){ //adds a new occurence buet with two conditions 
   Term *t = find_term(index, word);

    if (t == NULL) {//t= null means that the term has nort been found throughtout the index
        t = create_term(word);// so we create term t
        if (t == NULL) {
            return;
        }



        t->next = index->terms; // the term t struct has a next thta sees the next term
        index->terms = t;//this adds the new term at the start of the index
        index->term_count++;

        t->postings = create_posting(document_id);// this createes a new posting for that new term
        if (t->postings == NULL) {//if there is no space then we stop 
            return;
        }
        index->posting_count++;// thsi just to increases how many postings wwe have  rterms we have
        return;
    }
    Posting *last = t->postings;// now we start another case where that if the term x is found in the index
    while (last->next != NULL) {//this walks until we are on the last posting box
        last = last->next;
    }

    if (last->document_id == document_id) {//if its the same document as the last box we just add 1 to the frequency
        last->frequency++;
        return;
    }

    Posting *p = create_posting(document_id);//if its a new document we make a new box with frequency 1
    if (p == NULL) {
        return;
    }
    last->next = p;//this puts the new box after the last one
    index->posting_count++;

}
Posting *get_postings(const Index *index, const char *word) {
    Term *t = find_term(index, word);     
    if (t == NULL) {                 
        return NULL;
    }
    return t->postings;                 
}
void print_index_statistics(const Index *index) {//this prints the unique terms, postings and total words
    int total_words = 0;
    Term *t = index->terms;
    while (t != NULL) {
        Posting *p = t->postings;
        while (p != NULL) {
            total_words += p->frequency;//adding all the frequencies gives the total words
            p = p->next;
        }
        t = t->next;
    }
    printf("Unique terms:   %d\n", index->term_count);
    printf("Postings:       %d\n", index->posting_count);
    printf("Total words:    %d\n", total_words);
}
void free_index(Index *index) {
    Term *t = index->terms;
    while (t != NULL) {
        // start by d=freeing every posting from this term
        Posting *p = t->postings;
        while (p != NULL) {
            Posting *next_p = p->next;   // save the address of the next posting
            free(p);                // free current posting
            p = next_p;                  //  go tot the next one
        }

        Term *next_t = t->next;
        free(t->word);                 // free the word string inside the term
        free(t);                    // free all o fthe term box
        t = next_t;
    }
    free(index);                        // finall free the index
}
int save_index(const Index *index, const char *filename) {//this saves the whole index into a text file
    if (index == NULL || filename == NULL) {
        return 0;
    }
    FILE *f = fopen(filename, "w");//this opens the file for writing
    if (f == NULL) {//if the file could not be opened we stop
        return 0;//0 means saving failed
    }
    fprintf(f, "INDEX %d %d\n", index->term_count, index->posting_count);//the first line has the number of terms and postings

    Term *t = index->terms;
    while (t != NULL) {
        //this counts how many postings the term has before writing them
        int count = 0;
        Posting *p = t->postings;
        while (p != NULL) {
            count++;
            p = p->next;
        }
        fprintf(f, "%s %d\n", t->word, count);//this writes the word and how many postings it has

        //now we walk the postings again and write each one
        p = t->postings;
        while (p != NULL) {
            fprintf(f, "%d %d\n", p->document_id, p->frequency);//each line is the document id and the frequency
            p = p->next;
        }
        t = t->next;
    }
    fclose(f);//this closes the file when we are done
    return 1;
}
Index *load_index(const char *filename) {//this reads the file and builds the index again in memory
    if (filename == NULL) {
        return NULL;
    }
    FILE *f = fopen(filename, "r");//this opens the file for reading
    if (f == NULL) {
        return NULL;
    }
    int term_total = 0, posting_total = 0;
    if (fscanf(f, "INDEX %d %d", &term_total, &posting_total) != 2) {//if the first line is not right the file is not an index
        fclose(f);
        return NULL;
    }
    Index *index = create_index();
    if (index == NULL) {
        fclose(f);
        return NULL;
    }

    char word[1024];
    int count;
    for (int i = 0; i < term_total; i++) {
        if (fscanf(f, "%1023s %d", word, &count) != 2) {//this reads the word and how many postings it has
            free_index(index);
            fclose(f);
            return NULL;
        }
        Term *t = create_term(word);
        if (t == NULL) {
            free_index(index);
            fclose(f);
            return NULL;
        }
        t->next = index->terms;//same as add_occurrence the new term points to the old first term
        index->terms = t;//this puts the new term at the start of the index
        index->term_count++;

        Posting *last = NULL;//this term has no postings yet
        for (int j = 0; j < count; j++) {
            int doc, freq;
            if (fscanf(f, "%d %d", &doc, &freq) != 2) {
                free_index(index);
                fclose(f);
                return NULL;
            }
            Posting *p = create_posting(doc);//this makes a new box for the document
            if (p == NULL) {
                free_index(index);
                fclose(f);
                return NULL;
            }
            p->frequency = freq;//create_posting sets 1 so we put the real frequency from the file
            if (last == NULL) {
                t->postings = p;//if its the first posting it becomes the head
            } else {
                last->next = p;//this puts the new box after the last one
            }
            last = p;//now p is the last box
            index->posting_count++;
        }
    }
    fclose(f);
    return index;
}

