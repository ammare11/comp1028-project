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

int main(void){
    int user_choice;
    bool loop = true;
    bool doc_loaded = false;
    bool index_built = false;
    bool searched = false;
    
    do {
        display_menu(); 
        printf("Enter the number of the functionality that you want to use:");  

        if (scanf("%d",&user_choice) != 1) {
            printf("Please enter an integer only.\n");
            while (getchar() != '\n');
            continue;
        }

        
        switch (user_choice){
            case 1:
                printf("\n------------ Loading Document Collection ------------\n");
                doc_loaded = true; 
                break;
                
            case 2:
                if (!doc_loaded){
                    printf("\nBuilding index failed. Please load the document first (option 1).\n");
                } else {
                    printf("\n------------ Building Inverted Index ------------\n");
                    index_built = true; 
                }
                break;
                 
            case 3:
                if (!index_built){
                    printf("\nShowing statistics failed. Please build the index first (option 2).\n");
                } else {
                    printf("\n------------ Showing Statistics ------------\n");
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
    
    return 0;
    
} 
