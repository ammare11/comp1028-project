#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ranking.h"
#include "../bm25/bm25.h"

QueryMode parse_query_mode(const char *query, char *clean_query, size_t size)
{
    if (clean_query == NULL || size == 0)
    {
        return QUERY_INVALID;
    }

    clean_query[0] = '\0';
    if (query == NULL)
    {
        return QUERY_INVALID;
    }

    int has_and = 0;
    int has_or = 0;
    size_t clean_length = 0;
    const char *current = query;

    while (*current != '\0')
    {
        while (*current != '\0' && isspace((unsigned char)*current))
        {
            current++;
        }

        if (*current == '\0')
        {
            break;
        }

        const char *word = current;
        while (*current != '\0' && !isspace((unsigned char)*current))
        {
            current++;
        }

        size_t word_length = (size_t)(current - word);
        if (word_length == 3 && memcmp(word, "AND", 3) == 0)
        {
            has_and = 1;
            continue;
        }
        if (word_length == 2 && memcmp(word, "OR", 2) == 0)
        {
            has_or = 1;
            continue;
        }

        size_t separator_length = clean_length > 0 ? 1 : 0;
        if (word_length + separator_length >= size - clean_length)
        {
            clean_query[0] = '\0';
            return QUERY_INVALID;
        }

        if (separator_length > 0)
        {
            clean_query[clean_length++] = ' ';
        }
        memcpy(clean_query + clean_length, word, word_length);
        clean_length += word_length;
        clean_query[clean_length] = '\0';
    }

    if (has_and && has_or)
    {
        clean_query[0] = '\0';
        return QUERY_INVALID;
    }

    return has_and ? QUERY_AND : QUERY_OR;
}

size_t remove_duplicate_words(const char *words[],
                              size_t word_count,
                              const char *unique_words[])
{
    if (words == NULL || unique_words == NULL)
    {
        return 0;
    }

    size_t unique_count = 0;
    for (size_t i = 0; i < word_count; i++)
    {
        if (words[i] == NULL)
        {
            continue;
        }

        int is_duplicate = 0;
        for (size_t j = 0; j < unique_count; j++)
        {
            if (strcmp(unique_words[j], words[i]) == 0)
            {
                is_duplicate = 1;
                break;
            }
        }

        if (!is_duplicate)
        {
            unique_words[unique_count++] = words[i];
        }
    }

    return unique_count;
}

void apply_boolean_filter(const Index *index,
                          const char *query_words[],
                          size_t word_count,
                          QueryMode mode,
                          int total_docs,
                          double scores[])
{
    if (index == NULL || query_words == NULL ||
        scores == NULL || total_docs <= 0)
    {
        for (int d = 1; d <= total_docs; d++)
        {
            scores[d] = 0.0;
        }
        return;
    }

    int *hits = calloc((size_t)total_docs + 1, sizeof(int));
    if (hits == NULL)
    {
        for (int d = 1; d <= total_docs; d++)
        {
            scores[d] = 0.0;
        }
        return;
    }

    for (size_t i = 0; i < word_count; i++)
    {
        Posting *posting = get_postings(index, query_words[i]);

        while (posting != NULL)
        {
            if (posting->document_id >= 1 &&
                posting->document_id <= total_docs)
            {
                hits[posting->document_id]++;
            }

            posting = posting->next;
        }
    }

    for (int d = 1; d <= total_docs; d++)
    {
        int passes =
            mode == QUERY_AND
                ? (word_count > 0 && hits[d] == (int)word_count)
                : hits[d] >= 1;

        if (!passes)
        {
            scores[d] = 0.0;
        }
    }

    free(hits);
}

/*
    score_word

    Works out how well each document matches ONE word from the query.
    For every document that has the word, we calculate its BM25 score
    and add it to scores[doc_id].

    We ADD (+=) instead of overwrite, so for a query like "apple banana"
    we can just call this once per word and the scores pile up.
*/
void score_word(const Index *index, const char *word,
                int total_docs, const int doc_lengths[],
                double avg_length, double scores[])
{
    // if anything we need is missing, there's nothing to score
    if (index == NULL || word == NULL ||
        doc_lengths == NULL || scores == NULL ||
        total_docs <= 0)
    {
        return;
    }

    // ask the index which documents have this word
    Posting *p = get_postings(index, word);

    // NULL means no document has the word, so no score to add
    if (p == NULL)
    {
        return;
    }

    // first walk through the list just to count it:
    // the number of postings = how many documents have the word (df)
    int df = 0;

    Posting *current = p;

    while (current != NULL)
    {
        df++;
        current = current->next;
    }

    // rare words are worth more than common ones, idf measures that
    double idf = calculate_idf(total_docs, df);

    // now walk through the list again and actually score each document
    p = get_postings(index, word);

    while (p != NULL)
    {

        int doc_id = p->document_id;
        int tf = p->frequency; // how many times the word is in this document

        // safety check so we never write outside the scores array
        if (doc_id >= 1 && doc_id <= total_docs)
        {

            int doc_length = doc_lengths[doc_id];

            // add this word's score on top of what the document already has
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
    rank_results

    Turns the scores array into a ranked list of results.
    Documents with a score of 0 didn't match at all, so we skip them.

    If there are more matching documents than space in results[],
    we keep only the best ones (not just the first ones we see),
    then sort them so the best match comes first.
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

    // go through every document (doc IDs start at 1)
    for (int d = 1; d <= total_docs; d++)
    {
        // score 0 means the document didn't match, so skip it
        if (scores[d] <= 0)
        {
            continue;
        }

        // still room in the list: just add the document
        if (count < max_results)
        {
            results[count].document_id = d;
            results[count].score = scores[d];

            count++;
        }
        else
        {
            // the list is full, so find the weakest document we kept so far
            int min_index = 0;

            for (int i = 1; i < count; i++)
            {
                if (results[i].score < results[min_index].score)
                {
                    min_index = i;
                }
            }

            // if this document is better than the weakest one, swap it in
            if (scores[d] > results[min_index].score)
            {
                results[min_index].document_id = d;
                results[min_index].score = scores[d];
            }
        }
    }

    // sort the list so the highest score comes first (selection sort):
    // each round finds the best of what's left and moves it to the front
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

        // swap the best one into place
        if (max_index != i)
        {
            Result temp = results[i];
            results[i] = results[max_index];
            results[max_index] = temp;
        }
    }

    // tell the caller how many results are in the list
    return count;
}
