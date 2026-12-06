#include "search.h"

int main(void)
{
    char keyword[50];

    // Read up to 49 characters, leaving space for the ending '\0'.
    printf("Enter a keyword to search: ");
    if (scanf("%49s", keyword) != 1)
    {
        printf("No keyword entered.\n");
        return 1;
    }

    searchAllDocuments("test_documents", keyword);

    return 0;
}

// Return 1 if we searched the file, or 0 if we could not open it.
static int searchOneDocument(const char *folder, const char *filename, const char *keyword)
{
    char file_path[MAX_PATH];
    int path_length = snprintf(file_path, sizeof(file_path), "%s/%s", folder, filename);
    if (path_length >= MAX_PATH)
    {
        printf("Could not open file: path is too long.\n");
        return 0;
    }

    FILE *file = fopen(file_path, "r");
    if (file == NULL)
    {
        printf("Could not open file %s\n", file_path);
        return 0;
    }

    int frequency = searchKeyword(file, keyword);
    fclose(file);

    if (frequency > 0)
    {
        printf("Keyword found in %s\n", file_path);
    }
    printf("Keyword frequency in %s: %d\n", file_path, frequency);

    return 1;
}

void searchAllDocuments(const char *folder, const char *keyword)
{
    if (folder == NULL || keyword == NULL)
    {
        return;
    }

    // "*.txt" asks Windows to look for text files in this folder.
    char pattern[MAX_PATH];
    int pattern_length = snprintf(pattern, sizeof(pattern), "%s/*.txt", folder);
    if (pattern_length >= MAX_PATH)
    {
        printf("Document folder path is too long.\n");
        return;
    }

    WIN32_FIND_DATAA file_info;
    HANDLE file_search = FindFirstFileA(pattern, &file_info);
    if (file_search == INVALID_HANDLE_VALUE)
    {
        printf("Could not find text documents in %s\n", folder);
        return;
    }

    int documents_searched = 0;

    // FindFirstFileA already gave us the first result. Check it before moving on.
    do
    {
        // Windows can also return folders whose names end in .txt.
        int is_folder = file_info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY;
        if (!is_folder)
        {
            documents_searched += searchOneDocument(folder, file_info.cFileName, keyword);
        }
    } while (FindNextFileA(file_search, &file_info));

    DWORD find_error = GetLastError();
    FindClose(file_search);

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
    if (file == NULL || keyword == NULL || keyword[0] == '\0')
    {
        return 0;
    }

    // Leave space for the ending '\0' before copying the keyword.
    char lowercase_keyword[256];
    if (strlen(keyword) >= sizeof(lowercase_keyword))
    {
        return 0;
    }

    // Lowercase a copy so the caller's keyword stays as entered.
    strcpy(lowercase_keyword, keyword);
    convertToLowercase(lowercase_keyword);

    char word[256];
    size_t word_length = 0;
    int word_too_long = 0;
    int frequency = 0;
    int character; // fgetc returns a character or EOF (end of file).

    do
    {
        character = fgetc(file);

        // Match the index tokenizer: only letters and digits form a word.
        if (character != EOF && isalnum((unsigned char)character))
        {
            if (word_length < sizeof(word) - 1)
            {
                word[word_length] = tolower(character);
                word_length++;
            }
            else
            {
                // Keep reading, but skip this word when it ends.
                word_too_long = 1;
            }
        }
        else
        {
            // A separator or the end of the file finishes the word.
            if (word_length > 0 && !word_too_long)
            {
                word[word_length] = '\0';
                if (strcmp(word, lowercase_keyword) == 0)
                {
                    frequency++;
                }
            }

            word_length = 0;
            word_too_long = 0;
        }
    } while (character != EOF);

    return frequency;
}
