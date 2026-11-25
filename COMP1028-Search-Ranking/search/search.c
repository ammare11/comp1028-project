#include "search.h"
#include <windows.h>
#include <stdio.h>
#include <ctype.h>
#include <stddef.h>
#include <string.h>

int main(void)
{
    char keyword[50];

    // Read one word and stop if no keyword was entered.
    printf("Enter a keyword to search: ");
    if (scanf("%49s", keyword) != 1)
    {
        printf("No keyword entered.\n");
        return 1;
    }

    // Normalize the keyword so its case matches words in the documents.
    convertToLowercase(keyword);
    searchAllDocuments("test_documents", keyword);

    return 0;
}

// Search every text file directly inside the supplied folder.
void searchAllDocuments(const char *folder, const char *keyword)
{
    char pattern[MAX_PATH];
    char file_path[MAX_PATH];
    WIN32_FIND_DATAA find_data;
    HANDLE search_handle;
    int documents_searched = 0;

    if (folder == NULL || keyword == NULL)
    {
        return;
    }

    // Build a Windows file-search pattern for .txt files.
    if (snprintf(pattern, sizeof(pattern), "%s/*.txt", folder) >= (int)sizeof(pattern))
    {
        printf("Document folder path is too long.\n");
        return;
    }

    search_handle = FindFirstFileA(pattern, &find_data);

    if (search_handle == INVALID_HANDLE_VALUE)
    {
        printf("Could not find text documents in %s\n", folder);
        return;
    }

    do
    {
        // Skip folders that happen to match the *.txt pattern.
        if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            continue;
        }

        if (snprintf(file_path, sizeof(file_path), "%s/%s", folder, find_data.cFileName) >= (int)sizeof(file_path))
        {
            printf("Could not open file: path is too long.\n");
            continue;
        }

        FILE *file = fopen(file_path, "r");

        if (file == NULL)
        {
            printf("Could not open file %s\n", file_path);
            continue;
        }

        int frequency = searchKeyword(file, keyword);
        documents_searched++;

        if (frequency > 0)
        {
            printf("Keyword found in %s\n", file_path);
        }

        printf("Keyword frequency in %s: %d\n",
               file_path, frequency);

        fclose(file);
    } while (FindNextFileA(search_handle, &find_data));

    DWORD find_error = GetLastError();
    FindClose(search_handle);

    if (find_error != ERROR_NO_MORE_FILES)
    {
        printf("An error occurred while reading the document folder.\n");
    }

    printf("Documents searched: %d\n", documents_searched);
}

void convertToLowercase(char str[])
{
    if (str == NULL)
    {
        return;
    }

    for (int i = 0; str[i] != '\0'; i++)
    {
        str[i] = tolower((unsigned char)str[i]);
    }
}

int searchKeyword(FILE *file, const char keyword[])
{
    // A missing file or an empty keyword cannot produce a match.
    if (file == NULL || keyword == NULL || keyword[0] == '\0')
    {
        return 0;
    }

    char normalized_keyword[256];
    size_t keyword_length = 0;

    // Copy and lowercase the keyword without overflowing its buffer.
    while (keyword[keyword_length] != '\0' && keyword_length < sizeof(normalized_keyword) - 1)
    {
        normalized_keyword[keyword_length] =
            tolower((unsigned char)keyword[keyword_length]);
        keyword_length++;
    }

    if (keyword[keyword_length] != '\0')
    {
        return 0;
    }

    normalized_keyword[keyword_length] = '\0';

    char word[256];
    size_t word_length = 0;
    int word_too_long = 0;
    int frequency = 0;
    int character;

    // Read character by character so punctuation can separate words.
    while ((character = fgetc(file)) != EOF)
    {
        unsigned char ch = (unsigned char)character;
        int is_word_character =
            isalnum(ch) || ch == '_' || ch == '\'';

        if (is_word_character)
        {
            if (word_length < sizeof(word) - 1)
            {
                word[word_length++] =
                    tolower((unsigned char)ch);
            }
            else
            {
                word_too_long = 1;
            }
        }
        else
        {
            if (!word_too_long && word_length > 0)
            {
                word[word_length] = '\0';
                if (strcmp(word, normalized_keyword) == 0)
                {
                    frequency++;
                }
            }

            word_length = 0;
            word_too_long = 0;
        }
    }

    if (!word_too_long && word_length > 0)
    {
        word[word_length] = '\0';
        if (strcmp(word, normalized_keyword) == 0)
        {
            frequency++;
        }
    }

    return frequency;
}
