#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include "../ammar_inverted_index/index.h"
#include "../Source/source-code/tokenizer.h"
#include "../COMP1028-Search-Ranking/ranking.h"

#define MAX_DOCS 1000
#define MAX_PATH 256

// Document IDs start at 1, so slot 0 of each array is unused
char *doc_paths[MAX_DOCS + 1];
char *doc_texts[MAX_DOCS + 1];
int doc_lengths[MAX_DOCS + 1];
int total_docs = 0;
double avg_length = 0.0;
Index *my_index = NULL;


void display_menu(){
    printf("\n------------------------------------------\n");
    printf("   DOCUMENT SEARCH & RETRIEVAL SYSTEM   \n");
    printf("------------------------------------------\n");
    printf("1. Load Collection\n");
    printf("2. Build Index\n");
    printf("3. Show Statistics\n");
    printf("4. Search\n");
    printf("5. View Document\n");
    printf("6. Save Results/Report\n");
    printf("7. Exit\n");
    printf("------------------------------------------\n");
}

void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

bool read_line(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buffer, size, stdin) == NULL) {
        return false;
    }
    if (strchr(buffer, '\n') == NULL) {
        clear_input();
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
    return true;
}

char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *text = malloc(size + 1);
    if (text == NULL) {
        fclose(f);
        return NULL;
    }
    size_t got = fread(text, 1, size, f);
    text[got] = '\0';
    fclose(f);
    return text;
}

void free_documents(void) {
    for (int d = 1; d <= total_docs; d++) {
        free(doc_texts[d]);
        free(doc_paths[d]);
    }
    total_docs = 0;
}

bool load_collection(const char *list_path) {
    FILE *list = fopen(list_path, "r");
    if (list == NULL) {
        printf("Cannot open list file: %s\n", list_path);
        return false;
    }

    if (my_index != NULL) {
        free_index(my_index);
        my_index = NULL;
    }
    free_documents();

    char line[MAX_PATH];
    while (total_docs < MAX_DOCS && fgets(line, MAX_PATH, list) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        char *text = read_file(line);
        if (text == NULL) {
            printf("Cannot open %s, skipped\n", line);
            continue;
        }
        char *path = malloc(strlen(line) + 1);
        if (path == NULL) {
            free(text);
            continue;
        }
        strcpy(path, line);

        total_docs++;
        doc_texts[total_docs] = text;
        doc_paths[total_docs] = path;
    }
    fclose(list);

    printf("Loaded %d documents\n", total_docs);
    return true;
}

bool build_index(void) {
    if (my_index != NULL) {
        free_index(my_index);
    }
    my_index = create_index();
    if (my_index == NULL) {
        printf("Not enough memory to build the index.\n");
        return false;
    }

    long sum = 0;
    for (int d = 1; d <= total_docs; d++) {
        // count_tokens must run first because tokenize modifies its input
        size_t n = count_tokens(doc_texts[d]);
        doc_lengths[d] = (int)n;
        sum += (long)n;

        char *copy = malloc(strlen(doc_texts[d]) + 1);
        char **tokens = malloc((n + 1) * sizeof(char *));
        if (copy == NULL || tokens == NULL) {
            free(copy);
            free(tokens);
            free_index(my_index);
            my_index = NULL;
            printf("Not enough memory to build the index.\n");
            return false;
        }
        strcpy(copy, doc_texts[d]);

        size_t got = tokenize(copy, tokens, n + 1);
        for (size_t i = 0; i < got; i++) {
            add_occurrence(my_index, tokens[i], d);
        }

        free(tokens);
        free(copy);
    }

    avg_length = (double)sum / total_docs;
    printf("Index built: %d terms, %d postings\n", my_index->term_count, my_index->posting_count);
    return true;
}

void view_document(void) {
    int id;
    printf("Enter document ID (1-%d): ", total_docs);
    fflush(stdout);

    int read_count = scanf("%d", &id);
    if (read_count == EOF) {
        return;
    }
    clear_input();

    if (read_count != 1 || id < 1 || id > total_docs) {
        printf("Invalid document ID.\n");
        return;
    }
    printf("%s\n", doc_paths[id]);
    printf("%s\n", doc_texts[id]);
}

int main(void){
    int user_choice;
    bool loop = true;
    bool doc_loaded = false;
    bool index_built = false;
    bool searched = false;
    char list_path[MAX_PATH];
    
    do {
        display_menu(); 
        printf("Enter the number of the functionality that you want to use:");  

        fflush(stdout);

        int read_count = scanf("%d",&user_choice);
        if (read_count == EOF) {
            loop = false;
            continue;
        }
        clear_input();

        if (read_count != 1) {
            printf("Please enter an integer only.\n");
            continue;
        }

        
        switch (user_choice){
            case 1:
                printf("\n------------ Loading Document Collection ------------\n");
                if (!read_line("List file (Enter for data/collection.txt): ", list_path, MAX_PATH)) {
                    loop = false;
                    break;
                }
                if (list_path[0] == '\0') {
                    strcpy(list_path, "data/collection.txt");
                }
                if (load_collection(list_path)) {
                    doc_loaded = total_docs > 0;
                    index_built = false;
                    searched = false;
                }
                break;
                
            case 2:
                if (!doc_loaded){
                    printf("\nBuilding index failed. Please load the document first (option 1).\n");
                } else {
                    printf("\n------------ Building Inverted Index ------------\n");
                    index_built = build_index();
                    searched = false;
                }
                break;
                 
            case 3:
                if (!index_built){
                    printf("\nShowing statistics failed. Please build the index first (option 2).\n");
                } else {
                    printf("\n------------ Showing Statistics ------------\n");
                    print_index_statistics(my_index);
                    printf("Documents:      %d\n", total_docs);
                    printf("Avg length:     %.2f words\n", avg_length);
                }
                break;
                
            case 4:
                if (!index_built){
                    printf("\nSearching failed. Please build the index first (option 2).\n");
                } else {
                    printf("\n------------ Search Query ------------\n");
                    searched = true; 
                }
                break;
                
            case 5:
                if (!doc_loaded){
                    printf("\nViewing document failed. Please load the document first (option 1).\n");
                } else {
                    printf("\n------------ Viewing Documents ------------\n");
                    view_document();
                }
                break;
                
            case 6:
                if (!searched){
                    printf("\nSaving results failed. Please do the search query first (option 4).\n");
                } else {
                    printf("\n------------ Saving Results ------------\n");
                }
                break;
                
            case 7:
                printf("\n------------ Exiting the program ------------\n");
                loop = false; 
                break;

            default:
                printf("\nInvalid choice. Choice must be an integer between 1 and 7.\n");
                break;
        }    

    } while (loop);

    if (my_index != NULL) {
        free_index(my_index);
    }
    free_documents();
    
    return 0;
    
} 
