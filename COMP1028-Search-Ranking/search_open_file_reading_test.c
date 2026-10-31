#include <stdio.h>
#include <string.h>
#include <ctype.h>

int main(void)
{

    char *documents[3] = {
        "test_documents/doc1.txt",
        "test_documents/doc2.txt",
        "test_documents/doc3.txt"};

    char keyword[50];
    char line[256];

    printf("Enter a keyword to search: ");
    scanf("%49s", keyword);

    // lowercase the keyword
    for (int j = 0; keyword[j] != '\0'; j++)
    {
        keyword[j] = tolower((unsigned char)keyword[j]);
    }

    // Loop through each document and search for the keyword
    for (int i = 0; i < 3; i++)
    {
        FILE *file = fopen(documents[i], "r");
        if (file == NULL)
        {
            printf("Could not open file %s\n", documents[i]);
            continue;
        }

        int frequency = 0;
        while (fgets(line, sizeof(line), file))
        {
            char *word = strtok(line, " \t\n\r.,!?;:-)");

            while (word != NULL)
            {

                // lowercase the word
                for (int j = 0; word[j] != '\0'; j++)
                {
                    word[j] = tolower((unsigned char)word[j]);
                }

                if (strcmp(word, keyword) == 0)
                {
                    frequency++;
                }

                word = strtok(NULL, " \t\n\r.,!?;:-)");
            }
        }

        if (frequency > 0)
        {
            printf("Keyword found in %s\n", documents[i]);
        }
        printf("Keyword frequency in %s: %d\n", documents[i], frequency);

        fclose(file);
    }

    return 0;
}
