#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <time.h>
#include "../ammar_inverted_index/index.h"

double elapsed_seconds(clock_t start);
void print_benchmark(int total_docs, const Index *my_index, double build_seconds,
                     double search_seconds, double linear_seconds);

#endif
