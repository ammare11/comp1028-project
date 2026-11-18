#include <stdio.h>
#include <stdbool.h>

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