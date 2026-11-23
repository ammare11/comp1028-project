#include "ranking.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../ammar_inverted_index/index.h"
#include "../ammar_inverted_index/index.c"

int rank_results(const double scores[], int total_docs,
                 Result results[], int max_results)
{
    if (scores == NULL || results == NULL ||
        total_docs <= 0 || max_results <= 0)
    {
        return 0;
    }

    int count = 0;

    // Step 1: Collect documents with positive scores
    for (int d = 1; d <= total_docs; d++)
    {
        if (scores[d] <= 0)
        {
            continue;
        }

        // Add document if results array is not full
        if (count < max_results)
        {
            results[count].document_id = d;
            results[count].score = scores[d];

            count++;
        }
        else
        {
            // Step 2: Find the lowest-scoring result
            int min_index = 0;

            for (int i = 1; i < count; i++)
            {
                if (results[i].score < results[min_index].score)
                {
                    min_index = i;
                }
            }

            // Step 3: Replace lowest score if new score is higher
            if (scores[d] > results[min_index].score)
            {
                results[min_index].document_id = d;
                results[min_index].score = scores[d];
            }
        }
    }

    // Step 4: Selection sort (highest score first)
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

    // Step 5: Return number of results
    return count;
}
/*
    Function 2: rank_results

    Collects documents with positive scores,
    keeps only the highest-scoring documents,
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

    // Step 1: Collect documents with positive scores
    for (int d = 1; d <= total_docs; d++)
    {
        if (scores[d] <= 0)
        {
            continue;
        }

        // Add document if results array is not full
        if (count < max_results)
        {
            results[count].document_id = d;
            results[count].score = scores[d];

            count++;
        }
        else
        {
            // Step 2: Find the lowest-scoring result
            int min_index = 0;

            for (int i = 1; i < count; i++)
            {
                if (results[i].score < results[min_index].score)
                {
                    min_index = i;
                }
            }

            // Step 3: Replace lowest score if new score is higher
            if (scores[d] > results[min_index].score)
            {
                results[min_index].document_id = d;
                results[min_index].score = scores[d];
            }
        }
    }

    // Step 4: Selection sort (highest score first)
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

    // Step 5: Return number of results
    return count;
}
