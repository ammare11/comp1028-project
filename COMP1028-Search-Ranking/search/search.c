#include "search.h"
#include <stdio.h>
#include "search.h"

int main(void)
{
    char *documents[3] = {
        "test_documents/doc1.txt",
        "test_documents/doc2.txt",
        "test_documents/doc3.txt"};

    char keyword[50];

    printf("Enter a keyword to search: ");
    scanf("%49s", keyword);

    convertToLowercase(keyword);

    for (int i = 0; i < 3; i++)
    {
        FILE *file = fopen(documents[i], "r");

        if (file == NULL)
        {
            printf("Could not open file %s\n", documents[i]);
            continue;
        }

        int frequency = searchKeyword(file, keyword);

        if (frequency > 0)
        {
            printf("Keyword found in %s\n", documents[i]);
        }

        printf("Keyword frequency in %s: %d\n",
               documents[i], frequency);

        fclose(file);
    }

    return 0;
}

void convertToLowercase(char str[])
{
    for (int i = 0; str[i] != '\0'; i++)
    {
        str[i] = tolower((unsigned char)str[i]);
    }
}

int searchKeyword(FILE *file, char keyword[])
{
    char line[256];
    int frequency = 0;

    while (fgets(line, sizeof(line), file))
    {
        char *word = strtok(line, " \t\n\r.,!?;:-)");

        while (word != NULL)
        {
            convertToLowercase(word);

            if (strcmp(word, keyword) == 0)
            {
                frequency++;
            }

            word = strtok(NULL, " \t\n\r.,!?;:-)");
        }
    }

    return frequency;
}
