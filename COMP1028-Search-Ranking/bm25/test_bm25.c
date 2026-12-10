#include <stdio.h>
#include "bm25.h"

int main()
{
    int total_docs = 4;
    int doc_freq = 2;

    int tf = 3;
    int doc_length = 5;

    double avg_length = 3.0;

    double idf;
    double score;

    // Calculate IDF
    idf = calculate_idf(total_docs, doc_freq);

    // Calculate BM25
    score = calculate_bm25(
        tf,
        doc_length,
        avg_length,
        idf);

    printf("===== BM25 TEST =====\n");

    printf("Total documents: %d\n", total_docs);
    printf("Document frequency: %d\n", doc_freq);
    printf("Term frequency: %d\n", tf);

    printf("IDF: %.4f\n", idf);

    printf("BM25 Score: %.4f\n", score);

    return 0;
}
