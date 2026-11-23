#include <stdio.h>
#include "benchmark.h"

double elapsed_seconds(clock_t start) {
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

void print_benchmark(int total_docs, const Index *my_index, double build_seconds, double search_seconds) {
    printf("\n------------ Benchmark ------------\n");
    printf("Documents:      %d\n", total_docs);
    printf("Unique terms:   %d\n", my_index->term_count);
    printf("Postings:       %d\n", my_index->posting_count);
    printf("Build time:     %.4f seconds\n", build_seconds);
    if (search_seconds < 0) {
        printf("Search time:    not run yet\n");
    } else {
        printf("Search time:    %.4f seconds\n", search_seconds);
    }
}
