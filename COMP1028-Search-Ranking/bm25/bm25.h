#ifndef BM25_H
#define BM25_H

double calculate_idf(int total_docs, int doc_freq);

double calculate_bm25(
    int tf,
    int doc_length,
    double avg_length,
    double idf);

#endif
