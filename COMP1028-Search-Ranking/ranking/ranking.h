#ifndef RANKING_H
#define RANKING_H

#include "../../ammar_inverted_index/index.h"

// One search result: a document and its BM25 score
typedef struct
{
    int document_id;
    double score;
} Result;

typedef enum
{
    QUERY_OR,
    QUERY_AND,
    QUERY_INVALID
} QueryMode;

// Removes uppercase AND/OR operators from a raw query and returns its mode.
QueryMode parse_query_mode(const char *query, char *clean_query, size_t size);

// Copies query words into unique_words, preserving their first-seen order.
size_t remove_duplicate_words(const char *words[],
                              size_t word_count,
                              const char *unique_words[]);

// Scores every document for ONE query word with BM25.
void score_word(const Index *index, const char *word,
                int total_docs, const int doc_lengths[],
                double avg_length, double scores[]);

// Sorts documents by score, highest first.
// Only documents with score > 0 are included.
int rank_results(const double scores[], int total_docs,
                 Result results[], int max_results);

// Applies a Boolean filter while retaining BM25 scores.
void apply_boolean_filter(const Index *index,
                          const char *query_words[],
                          size_t word_count,
                          QueryMode mode,
                          int total_docs,
                          double scores[]);

#endif
