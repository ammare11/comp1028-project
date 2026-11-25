#ifndef SEARCH_H
#define SEARCH_H

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>

// Function declarations
void convertToLowercase(char str[]);
int searchKeyword(FILE *file, const char keyword[]);
void searchAllDocuments(const char *folder, const char *keyword);

#endif
