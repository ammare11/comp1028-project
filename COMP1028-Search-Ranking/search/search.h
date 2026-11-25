#ifndef SEARCH_H
#define SEARCH_H

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include <windows.h>
#include <stdlib.h>

// Converts a string to lowercase.
void convertToLowercase(char str[]);

// Counts exact keyword matches in an open text file.
int searchKeyword(FILE *file, const char keyword[]);

// Searches every .txt file directly inside folder for keyword.
void searchAllDocuments(const char *folder, const char *keyword);

#endif
