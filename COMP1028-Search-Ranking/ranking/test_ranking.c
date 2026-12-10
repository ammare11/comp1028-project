#include <stdio.h>
#include "ranking.h"
#include "../../Source/source-code/tokenizer.h"
#include <assert.h>
#include <string.h>

static int evaluate_query(
    const char *query_text,
    const Index *index,
    int total_docs,
    const int doc_lengths[],
    double avg_length,
    Result results[],
    QueryMode *mode_out,
    size_t *word_count_out)
{
    char clean_query[256];
    char *tokens[50];
    const char *parsed_words[50];
    const char *query_words[50];
    QueryMode mode = parse_query_mode(
        query_text, clean_query, sizeof(clean_query));
    if (mode_out != NULL)
    {
        *mode_out = mode;
    }
    if (mode == QUERY_INVALID)
    {
        if (word_count_out != NULL)
        {
            *word_count_out = 0;
        }
        return -1;
    }

    size_t token_count = tokenize(clean_query, tokens, 50);
    size_t parsed_word_count = 0;
    for (size_t i = 0; i < token_count; i++)
    {
        parsed_words[parsed_word_count++] = tokens[i];
    }

    size_t query_word_count = remove_duplicate_words(
        parsed_words, parsed_word_count, query_words);
    if (word_count_out != NULL)
    {
        *word_count_out = query_word_count;
    }
    if (query_word_count == 0)
    {
        return 0;
    }

    double scores[4] = {0.0};
    for (size_t i = 0; i < query_word_count; i++)
    {
        score_word(index, query_words[i], total_docs, doc_lengths,
                   avg_length, scores);
    }

    apply_boolean_filter(
        index,
        query_words,
        query_word_count,
        mode,
        total_docs,
        scores);

    return rank_results(scores, total_docs, results, 3);
}

static void run_query(
    const char *query_text,
    const Index *index,
    int total_docs,
    const int doc_lengths[],
    double avg_length)
{
    Result results[3];
    size_t word_count = 0;
    int count = evaluate_query(query_text, index, total_docs,
                               doc_lengths, avg_length, results, NULL,
                               &word_count);
    printf("\nQuery: %s\n", query_text);
    printf("-------------------------\n");

    if (count < 0)
    {
        printf("Mixed AND/OR queries are not supported.\n");
        return;
    }
    if (word_count == 0)
    {
        printf("Please enter at least one word.\n");
        return;
    }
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

static void test_duplicate_query_words(void)
{
    Index *index = create_index();
    assert(index != NULL);
    add_occurrence(index, "energy", 1);

    const int doc_lengths[] = {0, 1};
    double duplicate_scores[] = {0.0, 0.0};
    double single_scores[] = {0.0, 0.0};
    const char *duplicate_words[] = {"energy", "energy"};
    const char *single_word[] = {"energy"};
    const char *unique_words[2];
    size_t duplicate_count = remove_duplicate_words(
        duplicate_words, 2, unique_words);
    assert(duplicate_count == 1);
    score_word(index, unique_words[0], 1, doc_lengths, 1.0, duplicate_scores);

    size_t single_count = remove_duplicate_words(
        single_word, 1, unique_words);

    assert(single_count == 1);
    score_word(index, unique_words[0], 1, doc_lengths, 1.0, single_scores);
    assert(duplicate_scores[1] == single_scores[1]);

    free_index(index);
    printf("PASS: duplicate query words are scored once\n");
}

static void test_boolean_query_parsing(
    const Index *index,
    int total_docs,
    const int doc_lengths[],
    double avg_length)
{
    Result results[3];
    QueryMode mode;
    size_t word_count;

    int count = evaluate_query("apple AND banana", index, total_docs,
                               doc_lengths, avg_length, results, &mode,
                               &word_count);
    assert(mode == QUERY_AND);
    assert(count == 1 && results[0].document_id == 3);

    count = evaluate_query("apple OR banana", index, total_docs,
                           doc_lengths, avg_length, results, &mode,
                           &word_count);
    assert(mode == QUERY_OR);
    assert(count == 3);
    assert(results[0].document_id == 3);
    assert(results[1].document_id == 2);
    assert(results[2].document_id == 1);

    count = evaluate_query("apple and banana", index, total_docs,
                           doc_lengths, avg_length, results, &mode,
                           &word_count);
    assert(mode == QUERY_OR);
    assert(count == 3);
    assert(results[0].document_id == 3);
    assert(results[1].document_id == 2);
    assert(results[2].document_id == 1);

    count = evaluate_query("apple AND banana OR mango", index, total_docs,
                           doc_lengths, avg_length, results, &mode,
                           &word_count);
    assert(mode == QUERY_INVALID);
    assert(count == -1);

    count = evaluate_query("AND", index, total_docs, doc_lengths,
                           avg_length, results, &mode, &word_count);
    assert(mode == QUERY_AND);
    assert(word_count == 0);
    assert(count == 0);

    printf("PASS: uppercase Boolean query parsing\n");
}
void test_top_n(void)
{
    double scores[] = {0, 0.1, 0.2, 0.3, 0.9, 0.8};

    Result results[2];

    int count = rank_results(scores, 5, results, 2);

    assert(count == 2);

    assert(results[0].document_id == 4);
    assert(results[1].document_id == 5);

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

    test_boolean_query_parsing(index, total_docs, doc_lengths, avg_length);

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
