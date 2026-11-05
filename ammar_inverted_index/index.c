#include <stdio.h>     
#include <stdlib.h>    
#include <string.h>     
#include "index.h"

Index *create_index(void) {
     Index *b = malloc(sizeof(Index));
    if (b == NULL) {
        return NULL;
    }
    b->terms= NULL;
    b->term_count = 0;
    b->posting_count = 0;
    return b;
}