#include <stdio.h>
#include "ranking.h"

// Function to test a search query
void run_query(
    const char *query_name,
    const char *query_words[],
    int word_count,
    const Index *index,
    int total_docs,
    const int doc_lengths[],
    double avg_length)
{
    // Initialise scores
    double scores[4] = {0.0};

    // Store results
    Result results[3];

    // Calculate BM25 for each query word
    for (int i = 0; i < word_count; i++)
    {
        score_word(
            index,
            query_words[i],
            total_docs,
            doc_lengths,
            avg_length,
            scores);
    }

    // Rank documents
    int count = rank_results(
        scores,
        total_docs,
        results,
        3);

    printf("\nQuery: %s\n", query_name);
    printf("-------------------------\n");

    if (count == 0)
    {
        printf("No results found.\n");
    }

    for (int i = 0; i < count; i++)
    {
        printf(
            "doc%d %.4f\n",
            results[i].document_id,
            results[i].score);
    }
}
