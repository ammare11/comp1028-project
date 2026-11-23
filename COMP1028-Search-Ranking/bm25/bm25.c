#include <stdio.h>
#include <math.h>
#include "bm25.h"

// Calculate Inverse Document Frequency (IDF)
double calculate_idf(int total_docs, int doc_freq)
{
    // Check invalid inputs
    if (total_docs <= 0 || doc_freq <= 0 ||
        doc_freq > total_docs)
    {
        return 0.0;
    }

    double idf;

    idf = log(1.0 +
              ((double)total_docs - doc_freq + 0.5) /
                  (doc_freq + 0.5));

    return idf;
}

// Calculate BM25 score for one query term
// in one document
double calculate_bm25(
    int tf,
    int doc_length,
    double avg_length,
    double idf)
{
    double k1 = 1.2;
    double b = 0.75;
    double length_norm;

    // Check invalid inputs
    if (tf <= 0 || doc_length < 0 ||
        avg_length <= 0)
    {
        return 0.0;
    }

    // Document length normalization
    length_norm = 1.0 - b +
                  b * doc_length / avg_length;

    // BM25 calculation
    return idf *
           (tf * (k1 + 1.0)) /
           (tf + k1 * length_norm);
}
