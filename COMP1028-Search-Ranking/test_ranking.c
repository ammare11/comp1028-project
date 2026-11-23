#include <stdio.h>
#include "ranking.h"
#include "../Source/source-code/tokenizer.h"
#include <assert.h>
#include "../ammar_inverted_index/index.h"

// Function to test a search query

void run_query(
    const char *query_text,
    const Index *index,
    int total_docs,
    const int doc_lengths[],
    double avg_length)
{
    // Create a modifiable copy of the query
    char query_buffer[256];

    snprintf(query_buffer, sizeof(query_buffer),
             "%s", query_text);

    // Tokenize the query
    char *tokens[50];

    size_t word_count = tokenize(
        query_buffer,
        tokens,
        50);

    // Initialise BM25 scores
    double scores[4] = {0.0};

    Result results[3];

    // Calculate score for every query word
    for (size_t i = 0; i < word_count; i++)
    {

        score_word(
            index,
            tokens[i],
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

    printf("\nQuery: %s\n", query_text);
    printf("-------------------------\n");

    if (count == 0)
    {
        printf("No results found.\n");
    }

    for (int i = 0; i < count; i++)
    {
        printf("doc%d %.4f\n",
               results[i].document_id,
               results[i].score);
    }
}
void test_top_n(void)
{
    double scores[] = {0, 0.1, 0.2, 0.3, 0.9, 0.8};

    Result results[2];

    int count = rank_results(scores, 5, results, 2);

    assert(count == 2);

    assert(results[0].document_id == 4);
    assert(results[0].score == 0.9);

    assert(results[1].document_id == 5);
    assert(results[1].score == 0.8);

    printf("PASS: Top-N ranking test\n");
}

int main(void)
{
    test_top_n();

    // 1. Create inverted index
    Index *index = create_index();

    if (index == NULL)
    {
        printf("Error creating index.\n");
        return 1;
    }

    // 2. Add documents

    // Document 1: apple mango
    add_occurrence(index, "apple", 1);
    add_occurrence(index, "mango", 1);

    // Document 2: banana orange banana
    add_occurrence(index, "banana", 2);
    add_occurrence(index, "orange", 2);
    add_occurrence(index, "banana", 2);

    // Document 3: apple banana apple orange
    add_occurrence(index, "apple", 3);
    add_occurrence(index, "banana", 3);
    add_occurrence(index, "apple", 3);
    add_occurrence(index, "orange", 3);

    // 3. Document information
    int total_docs = 3;

    int doc_lengths[4] = {
        0,
        2,
        3,
        4};

    double avg_length = 3.0;

    // 4. Test single-word queries

    run_query("banana", index, total_docs,
              doc_lengths, avg_length);

    run_query("apple", index, total_docs,
              doc_lengths, avg_length);

    run_query("mango", index, total_docs,
              doc_lengths, avg_length);

    // 5. Test missing word

    run_query("kiwi", index, total_docs,
              doc_lengths, avg_length);

    // 6. Test multiple-word query with tokenizer

    run_query("Apple, BANANA!", index, total_docs,
              doc_lengths, avg_length);

    // 7. Free memory

    free_index(index);

    return 0;
}
