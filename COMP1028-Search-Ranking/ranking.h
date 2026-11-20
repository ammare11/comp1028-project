
#ifndef RANKING_H
#define RANKING_H

#include "../ammar_inverted_index/index.h"

// One search result: a document and its BM25 score
typedef struct
{
    int document_id;
    double score;
} Result;

// Scores every document for ONE query word with BM25.
void score_word(const Index *index, const char *word,
                int total_docs, const int doc_lengths[],
                double avg_length, double scores[]);

// Sorts documents by score, highest first.
// Only documents with score > 0 are included.
int rank_results(const double scores[], int total_docs,
                 Result results[], int max_results);

#endif
