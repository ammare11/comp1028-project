#include <stdio.h>
#include "ranking.h"
#include "../Source/source-code/tokenizer.h"
#include <assert.h>
#include "../ammar_inverted_index/index.h"
#include <string.h>

static void append_unique_query_word(const char *query_words[],
                                     size_t *query_word_count,
                                     const char *word)
{
    for (size_t i = 0; i < *query_word_count; i++)
    {
        if (strcmp(query_words[i], word) == 0)
        {
            return;
        }
    }

    query_words[(*query_word_count)++] = word;
}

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

    QueryMode mode = QUERY_OR;
    int has_and = 0;
    int has_or = 0;
    const char *query_words[50];
    size_t query_word_count = 0;

    // Operators are lowercase after tokenization.
    for (size_t i = 0; i < word_count; i++)
    {
        if (strcmp(tokens[i], "and") == 0)
        {
            has_and = 1;
            continue;
        }

        if (strcmp(tokens[i], "or") == 0)
        {
            has_or = 1;
            continue;
        }

        append_unique_query_word(query_words, &query_word_count, tokens[i]);
    }

    if (has_and && has_or)
    {
        printf("\nQuery: %s\n", query_text);
        printf("-------------------------\n");
        printf("Mixed AND/OR queries are not supported.\n");
        return;
    }

    if (has_and)
    {
        mode = QUERY_AND;
    }

    // Score each unique query word once with BM25.
    for (size_t i = 0; i < query_word_count; i++)
    {
        score_word(
            index,
            query_words[i],
            total_docs,
            doc_lengths,
            avg_length,
            scores);
    }

    apply_boolean_filter(
        index,
        query_words,
        query_word_count,
        mode,
        total_docs,
        scores);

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

static size_t collect_unique_words(const char *query_text,
                                   const Index *index,
                                   int total_docs,
                                   const int doc_lengths[],
                                   double avg_length,
                                   double scores[])
{
    char query_buffer[256];
    snprintf(query_buffer, sizeof(query_buffer), "%s", query_text);

    char *tokens[50];
    size_t token_count = tokenize(query_buffer, tokens, 50);
    const char *query_words[50];
    size_t query_word_count = 0;

    for (size_t i = 0; i < token_count; i++)
    {
        if (strcmp(tokens[i], "and") == 0 || strcmp(tokens[i], "or") == 0)
        {
            continue;
        }

        append_unique_query_word(query_words, &query_word_count, tokens[i]);
    }

    for (size_t i = 0; i < query_word_count; i++)
    {
        score_word(index, query_words[i], total_docs, doc_lengths,
                   avg_length, scores);
    }

    return query_word_count;
}

static void test_duplicate_query_words(void)
{
    Index *index = create_index();
    assert(index != NULL);
    add_occurrence(index, "energy", 1);

    const int doc_lengths[] = {0, 1};
    double duplicate_scores[] = {0.0, 0.0};
    double single_scores[] = {0.0, 0.0};

    size_t duplicate_count = collect_unique_words(
        "energy energy", index, 1, doc_lengths, 1.0, duplicate_scores);
    size_t single_count = collect_unique_words(
        "energy", index, 1, doc_lengths, 1.0, single_scores);

    assert(duplicate_count == 1);
    assert(single_count == 1);
    assert(duplicate_scores[1] == single_scores[1]);

    free_index(index);
    printf("PASS: duplicate query words are scored once\n");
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
    test_duplicate_query_words();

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

    // 7. Boolean query tests
    run_query("apple AND banana", index, total_docs,
              doc_lengths, avg_length);

    run_query("apple OR banana", index, total_docs,
              doc_lengths, avg_length);

    run_query("mango AND orange", index, total_docs,
              doc_lengths, avg_length);

    run_query("energy energy", index, total_docs,
              doc_lengths, avg_length);

    const char *and_words[] = {"apple", "banana"};
    double and_scores[4] = {0.0};
    Result and_results[3];
    score_word(index, and_words[0], total_docs, doc_lengths,
               avg_length, and_scores);
    score_word(index, and_words[1], total_docs, doc_lengths,
               avg_length, and_scores);
    apply_boolean_filter(index, and_words, 2, QUERY_AND,
                         total_docs, and_scores);
    int and_count = rank_results(and_scores, total_docs, and_results, 3);
    assert(and_count == 1);
    assert(and_results[0].document_id == 3);

    double or_scores[4] = {0.0};
    Result or_results[3];
    score_word(index, and_words[0], total_docs, doc_lengths,
               avg_length, or_scores);
    score_word(index, and_words[1], total_docs, doc_lengths,
               avg_length, or_scores);
    apply_boolean_filter(index, and_words, 2, QUERY_OR,
                         total_docs, or_scores);
    assert(rank_results(or_scores, total_docs, or_results, 3) == 3);

    const char *missing_and_words[] = {"mango", "orange"};
    double missing_and_scores[4] = {0.0};
    score_word(index, missing_and_words[0], total_docs, doc_lengths,
               avg_length, missing_and_scores);
    score_word(index, missing_and_words[1], total_docs, doc_lengths,
               avg_length, missing_and_scores);
    apply_boolean_filter(index, missing_and_words, 2, QUERY_AND,
                         total_docs, missing_and_scores);
    assert(rank_results(missing_and_scores, total_docs, and_results, 3) == 0);
    printf("PASS: Boolean AND filtering\n");

    // 8. Free memory

    free_index(index);

    return 0;
}
