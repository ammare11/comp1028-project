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

int main(void)
{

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
        0, 2, 3, 4};

    double avg_length = 3.0;

    // 4. Test banana
    const char *banana[] = {"banana"};

    run_query("banana", banana, 1,
              index, total_docs, doc_lengths, avg_length);

    // 5. Test apple
    const char *apple[] = {"apple"};

    run_query("apple", apple, 1,
              index, total_docs, doc_lengths, avg_length);

    // 6. Test mango
    const char *mango[] = {"mango"};

    run_query("mango", mango, 1,
              index, total_docs, doc_lengths, avg_length);

    // 7. Test missing word
    const char *kiwi[] = {"kiwi"};

    run_query("kiwi", kiwi, 1,
              index, total_docs, doc_lengths, avg_length);

    // 8. Test multiple words
    const char *multiple[] = {"apple", "banana"};

    run_query("apple banana", multiple, 2,
              index, total_docs, doc_lengths, avg_length);

    // 9. Free memory
    free_index(index);

    return 0;
}
