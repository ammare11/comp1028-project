#include <stdio.h>
#include "ranking.h"
#include "bm25/bm25.h"

/*
    Function 1: score_word

    Finds documents containing the query word
    and calculates their BM25 scores.
*/
void score_word(const Index *index, const char *word,
                int total_docs, const int doc_lengths[],
                double avg_length, double scores[])
{
    // Check for invalid inputs
    if (index == NULL || word == NULL ||
        doc_lengths == NULL || scores == NULL ||
        total_docs <= 0)
    {
        return;
    }

    // Step 1: Get postings for the query word
    Posting *p = get_postings(index, word);

    // No document contains this word
    if (p == NULL)
    {
        return;
    }

    // Step 2: Calculate document frequency (df)
    int df = 0;

    Posting *current = p;

    while (current != NULL)
    {
        df++;
        current = current->next;
    }

    // Step 3: Calculate IDF
    double idf = calculate_idf(total_docs, df);

    // Step 4: Calculate BM25 score for each document
    p = get_postings(index, word);

    while (p != NULL)
    {

        int doc_id = p->document_id;
        int tf = p->frequency;

        // Check document ID is within valid range
        if (doc_id >= 1 && doc_id <= total_docs)
        {

            int doc_length = doc_lengths[doc_id];

            // Add BM25 score to the document
            scores[doc_id] += calculate_bm25(
                tf,
                doc_length,
                avg_length,
                idf);
        }

        p = p->next;
    }
}

/*
    Function 2: rank_results

    Collects documents with positive scores
    and sorts them from highest to lowest.
*/
int rank_results(const double scores[], int total_docs,
                 Result results[], int max_results)
{
    if (scores == NULL || results == NULL ||
        total_docs <= 0 || max_results <= 0)
    {
        return 0;
    }

    int count = 0;

    // Step 1: Collect documents with scores > 0
    for (int d = 1; d <= total_docs; d++)
    {

        if (scores[d] > 0 && count < max_results)
        {

            results[count].document_id = d;
            results[count].score = scores[d];

            count++;
        }
    }

    // Step 2: Selection sort (highest score first)
    for (int i = 0; i < count - 1; i++)
    {

        int max_index = i;

        for (int j = i + 1; j < count; j++)
        {

            if (results[j].score > results[max_index].score)
            {
                max_index = j;
            }
        }

        // Swap results
        if (max_index != i)
        {

            Result temp = results[i];

            results[i] = results[max_index];

            results[max_index] = temp;
        }
    }

    // Step 3: Return number of results
    return count;
}
