#ifndef INDEX_H
#define INDEX_H

// one posting: a document that contains the term, and how many times
typedef struct Posting {
    int document_id;
    int frequency;
    struct Posting *next;
} Posting;

// one term: a unique word and its posting list
typedef struct Term {
    char *word;               //our own copy 
    Posting *postings;        
    struct Term *next;   //next term address in the list
} Term;

// the whole index
typedef struct {
    Term *terms;          // head of the term list
    int term_count;            // number of unique terms
    int posting_count;            // number of postings
} Index;

// makes a new index
Index *create_index(void);

// adds an iccurance if the word is in the ocument id 
void add_occurrence(Index *index, const char *word, int document_id);

// searches for the word and return the term if found and null if not
Term *find_term(const Index *index, const char *word);

// finds the head address
Posting *get_postings(const Index *index, const char *word);

// prints the totla number of terms and posiing 
void print_index_statistics(const Index *index);

// frees at the end to prevent memory leak 
void free_index(Index *index);

//saved the index into a text file
int save_index(const Index *index, const char *filename);

//loads the index from the file into the memory 
Index *load_index(const char *filename);
#endif
