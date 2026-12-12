
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

#include "../source-code/tokenizer.h"
#include "../../ammar_inverted_index/index.h"
#include "../../COMP1028-Search-Ranking/ranking/ranking.h"

#define MAX_DOCS 1400
#define MAX_QUERIES 225
#define TOP_K 10
#define MAX_LINE 65536

static unsigned char relevant[MAX_QUERIES + 1][MAX_DOCS + 1];
static int relevant_count[MAX_QUERIES + 1];

// Read a whole document so words are not lost at line boundaries
static char *read_file(const char *path) {

    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        perror(path);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long length = ftell(file);

    if (length < 0 || (uintmax_t)length > SIZE_MAX - 1) {
        fclose(file);
        return NULL;
    }

    rewind(file);

    char *text = malloc((size_t)length + 1);

    if (text == NULL) {
        fclose(file);
        return NULL;
    }

    size_t got = fread(text, 1, (size_t)length, file);
    fclose(file);

    if (got != (size_t)length) {
        free(text);
        return NULL;
    }

    text[got] = '\0';
    return text;
}

// Load each document in list order
static int build_collection(
    const char *list_path,
    Index *index,
    int lengths[MAX_DOCS + 1],
    double *average
) {

    FILE *list = fopen(list_path, "r");

    if (list == NULL) {
        perror(list_path);
        return -1;
    }

    char path[MAX_LINE];
    int docs = 0;
    long long total_words = 0;

    while (fgets(path, sizeof(path), list) != NULL) {

        if (strchr(path, '\n') == NULL && !feof(list)) {
            fprintf(stderr, "Document list line is too long\n");
            fclose(list);
            return -1;
        }

        path[strcspn(path, "\r\n")] = '\0';

        if (path[0] == '\0' || docs == MAX_DOCS) {
            fprintf(stderr, "Blank path or too many documents\n");
            fclose(list);
            return -1;
        }

        docs++;

        char *text = read_file(path);

        if (text == NULL) {
            fclose(list);
            return -1;
        }

        size_t capacity = count_tokens(text);

        if (capacity > INT_MAX ||
            capacity > SIZE_MAX / sizeof(char *)) {
            free(text);
            fclose(list);
            return -1;
        }

        lengths[docs] = (int)capacity;
        total_words += (long long)capacity;

        if (capacity > 0) {

            char **words = malloc(capacity * sizeof(*words));

            if (words == NULL) {
                free(text);
                fclose(list);
                return -1;
            }

            size_t found = tokenize(text, words, capacity);

            if (found != capacity) {
                fprintf(stderr,
                    "Tokenizer count mismatch: document %d\n",
                    docs);

                free(words);
                free(text);
                fclose(list);
                return -1;
            }

            for (size_t i = 0; i < found; i++) {
                add_occurrence(index, words[i], docs);
            }

            free(words);
        }

        free(text);
    }

    if (ferror(list)) {
        fclose(list);
        return -1;
    }

    fclose(list);

    if (docs != MAX_DOCS) {
        fprintf(stderr,
            "Expected %d documents, found %d\n",
            MAX_DOCS, docs);
        return -1;
    }

    *average = (double)total_words / docs;

    printf("Indexed %d documents\n", docs);
    printf("Average document length: %.2f tokens\n", *average);

    return docs;
}

// Read Cranfield's relevance judgments
static int load_qrels(const char *path) {

    FILE *file = fopen(path, "r");

    if (file == NULL) {
        perror(path);
        return 0;
    }

    char line[1024];
    int rows = 0;

    while (fgets(line, sizeof(line), file) != NULL) {

        int qid, doc_id, grade;

        if (sscanf(line, "%d %d %d",
                   &qid, &doc_id, &grade) != 3 ||
            qid < 1 || qid > MAX_QUERIES ||
            doc_id < 1 || doc_id > MAX_DOCS) {

            fprintf(stderr, "Invalid Cranfield qrel: %s", line);
            fclose(file);
            return 0;
        }

        // Positive grades count as relevant
        relevant[qid][doc_id] = (unsigned char)(grade > 0);
        rows++;
    }

    fclose(file);

    if (rows == 0) {
        return 0;
    }

    for (int q = 1; q <= MAX_QUERIES; q++) {
        for (int d = 1; d <= MAX_DOCS; d++) {

            if (relevant[q][d]) {
                relevant_count[q]++;
            }
        }
    }

    printf("Loaded %d relevance judgments\n", rows);

    return 1;
}

// Run all queries and calculate the retrieval metrics
static int run_queries(
    const char *query_path,
    Index *index,
    const int lengths[MAX_DOCS + 1],
    double average,
    const char *ranked_path,
    const char *metrics_path
) {

    FILE *queries = fopen(query_path, "r");

    if (queries == NULL) {
        perror(query_path);
        return 0;
    }

    FILE *ranked_file = fopen(ranked_path, "w");
    FILE *metrics_file = fopen(metrics_path, "w");

    if (ranked_file == NULL || metrics_file == NULL) {

        perror("Could not create output files");

        if (ranked_file != NULL) fclose(ranked_file);
        if (metrics_file != NULL) fclose(metrics_file);

        fclose(queries);
        return 0;
    }

    double *scores = calloc(
        MAX_DOCS + 1, sizeof(*scores)
    );

    Result *ranked = malloc(
        MAX_DOCS * sizeof(*ranked)
    );

    if (scores == NULL || ranked == NULL) {

        free(scores);
        free(ranked);
        fclose(ranked_file);
        fclose(metrics_file);
        fclose(queries);

        return 0;
    }

    fprintf(metrics_file,
        "query_id,precision_at_5,precision_at_10,"
        "recall_at_10,reciprocal_rank,average_precision_at_10\n");

    char line[MAX_LINE];
    unsigned char seen[MAX_QUERIES + 1] = {0};

    int processed = 0;
    int ok = 1;

    double sum_p5 = 0.0;
    double sum_p10 = 0.0;
    double sum_r10 = 0.0;
    double sum_rr = 0.0;
    double sum_ap10 = 0.0;

    while (fgets(line, sizeof(line), queries) != NULL) {

        char *tab = strchr(line, '\t');

        if (tab == NULL) {
            fprintf(stderr, "Query line has no tab separator\n");
            ok = 0;
            break;
        }

        *tab = '\0';

        char *end;
        long qid_long = strtol(line, &end, 10);

        if (*end != '\0' ||
            qid_long < 1 ||
            qid_long > MAX_QUERIES ||
            seen[qid_long]) {

            fprintf(stderr, "Invalid query ID: %s\n", line);
            ok = 0;
            break;
        }

        int qid = (int)qid_long;
        seen[qid] = 1;

        char *query_text = tab + 1;
        query_text[strcspn(query_text, "\r\n")] = '\0';

        memset(scores, 0,
            (MAX_DOCS + 1) * sizeof(*scores));

        size_t capacity = count_tokens(query_text);

        if (capacity > 0) {

            char **words = malloc(
                capacity * sizeof(*words)
            );

            const char **inputs = malloc(
                capacity * sizeof(*inputs)
            );

            const char **unique = malloc(
                capacity * sizeof(*unique)
            );

            if (words == NULL ||
                inputs == NULL ||
                unique == NULL) {

                free(words);
                free(inputs);
                free(unique);

                ok = 0;
                break;
            }

            size_t found = tokenize(
                query_text, words, capacity
            );

            for (size_t i = 0; i < found; i++) {
                inputs[i] = words[i];
            }

            size_t unique_count = remove_duplicate_words(
                inputs, found, unique
            );

            for (size_t i = 0; i < unique_count; i++) {

                score_word(
                    index,
                    unique[i],
                    MAX_DOCS,
                    lengths,
                    average,
                    scores
                );
            }

            free(words);
            free(inputs);
            free(unique);
        }

        // Rank all matches for full MRR
        int ranked_count = rank_results(
            scores, MAX_DOCS, ranked, MAX_DOCS
        );

        int hits5 = 0;
        int hits10 = 0;
        double reciprocal_rank = 0.0;

        // Sum of precision at each relevant rank in the top 10
        double precision_sum = 0.0;

        for (int r = 0; r < ranked_count; r++) {

            int doc_id = ranked[r].document_id;
            int is_relevant = relevant[qid][doc_id] != 0;

            if (r < 5) {
                hits5 += is_relevant;
            }

            if (r < TOP_K) {

                hits10 += is_relevant;

                if (is_relevant) {
                    precision_sum += (double)hits10 / (r + 1);
                }

                fprintf(ranked_file,
                    "%d %d %d %.9f\n",
                    qid,
                    doc_id,
                    r + 1,
                    ranked[r].score
                );
            }

            if (is_relevant && reciprocal_rank == 0.0) {
                reciprocal_rank = 1.0 / (r + 1);
            }
        }

        double p5 = hits5 / 5.0;
        double p10 = hits10 / 10.0;

        double r10 = relevant_count[qid] == 0
            ? 0.0
            : (double)hits10 / relevant_count[qid];

        // AP@10: divide by the most relevant documents that fit in the top 10
        int max_hits = relevant_count[qid] < TOP_K
            ? relevant_count[qid]
            : TOP_K;

        double ap10 = max_hits == 0
            ? 0.0
            : precision_sum / max_hits;

        sum_p5 += p5;
        sum_p10 += p10;
        sum_r10 += r10;
        sum_rr += reciprocal_rank;
        sum_ap10 += ap10;

        fprintf(metrics_file,
            "%d,%.6f,%.6f,%.6f,%.6f,%.6f\n",
            qid, p5, p10, r10, reciprocal_rank, ap10
        );

        processed++;
    }

    if (ferror(queries)) {
        ok = 0;
    }

    if (processed != MAX_QUERIES) {
        fprintf(stderr,
            "Expected %d queries; processed %d\n",
            MAX_QUERIES, processed);
        ok = 0;
    }

    if (ok) {

        printf("\nEvaluated %d queries\n", processed);

        printf("Mean Precision@5:  %.6f\n",
            sum_p5 / processed);

        printf("Mean Precision@10: %.6f\n",
            sum_p10 / processed);

        printf("Mean Recall@10:    %.6f\n",
            sum_r10 / processed);

        printf("MRR (all ranks):   %.6f\n",
            sum_rr / processed);

        printf("MAP@10:            %.6f\n",
            sum_ap10 / processed);

        printf("\nRankings: %s\n", ranked_path);
        printf("Per-query metrics: %s\n", metrics_path);
    }

    free(scores);
    free(ranked);

    fclose(ranked_file);
    fclose(metrics_file);
    fclose(queries);

    return ok;
}

int main(void) {

    const char *list =
        "Source/cranfield/doclist.txt";

    const char *queries =
        "Source/cranfield/queries.tsv";

    const char *qrels =
        "Source/cranfield/raw/cranqrel";

    const char *ranked_output =
        "Source/cranfield/ranked_results.txt";

    const char *metrics_output =
        "Source/cranfield/metrics.csv";

    Index *index = create_index();

    if (index == NULL) {
        fprintf(stderr, "Could not create index\n");
        return 1;
    }

    int lengths[MAX_DOCS + 1] = {0};
    double average = 0.0;

    int ok = build_collection(
        list, index, lengths, &average
    ) == MAX_DOCS;

    if (ok) {
        ok = load_qrels(qrels);
    }

    if (ok) {
        ok = run_queries(
            queries,
            index,
            lengths,
            average,
            ranked_output,
            metrics_output
        );
    }

    free_index(index);

    return ok ? 0 : 1;
}
