#include <stdio.h>
#include <string.h>

int main(void)
{

    char words[4][20] = {"solar", "energy", "wind", "hydro"};
    char keyword[20];
    int found = 0;

    printf("Enter a keyword to search: ");
    scanf("%19s", keyword);

    for (int i = 0; i < 4; i++)
    {
        if (strcmp(words[i], keyword) == 0)
        {
            found = 1;
            break;
        }
    }

    if (found)
    {
        printf("Keyword found!\n");
    }
    else
    {
        printf("Keyword not found.\n");
    }

    return 0;
}