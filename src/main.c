#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include "../ammar_inverted_index/index.h"
#include "../Source/source-code/tokenizer.h"
#include "../COMP1028-Search-Ranking/ranking/ranking.h"
#include "../COMP1028-Search-Ranking/bm25/bm25.h"
#include "benchmark.h"

#define MAX_PATH_LEN 256
#define START_CAPACITY 64   // first size of the document arrays, they grow when full
#define CHINESE_DICTIONARY "Source/data/chinese_words.txt"   // word list used to split Chinese text

// doc ids start from 1, so we don't use index 0 of these arrays
// the arrays are made with malloc/realloc so there is no limit on the number of documents
// (Cranfield has 1,400 and 20 Newsgroups about 18,800)
char **doc_paths = NULL;
char **doc_texts = NULL;
int *doc_lengths = NULL;
int doc_capacity = 0;   // how many documents fit in the arrays right now
int total_docs = 0;
double avg_length = 0.0;
Index *my_index = NULL;
double last_build_seconds = 0.0;
double last_search_seconds = -1.0;   // time for one search using the index
double last_linear_seconds = -1.0;   // time for one search without the index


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
    printf("7. Save Index\n");
    printf("8. Load Saved Index\n");
    printf("9. Exit\n");
    printf("------------------------------------------\n");
}

// throw away whatever is left in the input after scanf (until enter is pressed)
void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

bool read_line(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    fflush(stdout);   // make sure the prompt shows up before we wait for input
    if (fgets(buffer, size, stdin) == NULL) {   // fgets reads the whole line including spaces
        return false;
    }
    // if there is no '\n' the line was too long, so clear the rest
    if (strchr(buffer, '\n') == NULL) {
        clear_input();
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';   //finds where the newline is, then we cut it off
    return true;
}

char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    // jump to the end to find the file size, then go back to the start
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *text = malloc(size + 1);   // +1 for the '\0' at the end
    if (text == NULL) {
        fclose(f);
        return NULL;
    }
    size_t got = fread(text, 1, size, f);   // read the whole file in one go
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

// makes the arrays twice as big when they are full
// returns false if there is not enough memory (the old arrays are still fine then)
bool grow_document_arrays(void) {
    int new_capacity = doc_capacity == 0 ? START_CAPACITY : doc_capacity * 2;
    // +1 because doc ids start from 1
    char **new_paths = realloc(doc_paths, (new_capacity + 1) * sizeof(char *));
    if (new_paths == NULL) {
        return false;
    }
    doc_paths = new_paths;   // realloc may move the array, so save the new address straight away

    char **new_texts = realloc(doc_texts, (new_capacity + 1) * sizeof(char *));
    if (new_texts == NULL) {
        return false;
    }
    doc_texts = new_texts;

    int *new_lengths = realloc(doc_lengths, (new_capacity + 1) * sizeof(int));
    if (new_lengths == NULL) {
        return false;
    }
    doc_lengths = new_lengths;

    doc_capacity = new_capacity;
    return true;
}

bool load_collection(const char *list_path) {
    FILE *list = fopen(list_path, "r");
    if (list == NULL) {
        printf("Cannot open list file: %s\n", list_path);
        return false;
    }
    // remove the old index and documents before loading new ones
    if (my_index != NULL) {
        free_index(my_index);
        my_index = NULL;
    }
    free_documents();

    char line[MAX_PATH_LEN];
    int skipped = 0;
    while (fgets(line, MAX_PATH_LEN, list) != NULL) {
        // no '\n' means the path was longer than MAX_PATH_LEN, so skip the rest of that line
        if (strchr(line, '\n') == NULL && !feof(list)) {
            int c;
            while ((c = fgetc(list)) != '\n' && c != EOF);
            printf("Path too long (more than %d characters), skipped\n", MAX_PATH_LEN - 1);
            skipped++;
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;   // skip empty lines
        }

        if (total_docs == doc_capacity && !grow_document_arrays()) {
            printf("Not enough memory for more documents, stopped at %s\n", line);
            skipped++;
            break;
        }

        char *text = read_file(line);
        if (text == NULL) {
            printf("Cannot open %s, skipped\n", line);
            skipped++;
            continue;
        }
        char *path = malloc(strlen(line) + 1);
        if (path == NULL) {
            free(text);
            skipped++;
            continue;
        }
        strcpy(path, line);

        total_docs++;
        doc_texts[total_docs] = text;
        doc_paths[total_docs] = path;
        doc_lengths[total_docs] = 0;   // filled in when the index is built
    }
    fclose(list);

    printf("Loaded %d documents\n", total_docs);
    if (skipped > 0) {
        printf("WARNING: %d document(s) were skipped, so the collection is not complete.\n", skipped);
    }
    return true;
}

bool build_index(void) {
    // with 0 documents the average length would be 0 / 0, so don't build
    if (total_docs == 0) {
        printf("No documents loaded. Please load a collection with at least one document (option 1).\n");
        return false;
    }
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
        // split the text into English and Chinese words
        // it works on its own copy, so the original text stays the same for option 5
        // the tokens are malloc'ed, so they are freed with free_tokens at the end
        char **tokens = NULL;
        size_t n = 0;
        if (!tokenize_multilingual_hybrid(doc_texts[d], &tokens, &n)) {
            free_index(my_index);
            my_index = NULL;
            printf("Not enough memory to build the index.\n");
            return false;
        }
        doc_lengths[d] = (int)n;
        sum += (long)n;

        for (size_t i = 0; i < n; i++) {
            if (is_stop_word(tokens[i])) {
                continue;   // skip common words like "the", "and", "is"
            }
            add_occurrence(my_index, tokens[i], d);
        }

        free_tokens(tokens, n);
    }

    avg_length = (double)sum / total_docs;
    printf("Index built: %d terms, %d postings\n", my_index->term_count, my_index->posting_count);
    return true;
}

#define PREVIEW_LENGTH 150
#define TOP_WORDS 10
#define BAR_WIDTH 30
#define MIN_WORD_LENGTH 3   //to ignore short words like "a", "is", "of"

// extracts only the file name from a path. e.g. "data/doc2.txt" gives "doc2.txt"
const char *file_name(const char *path) {
    // remember the position right after the last '/' or '\'
    int start = 0;
    for (int i = 0; path[i] != '\0'; i++) {
        if (path[i] == '/' || path[i] == '\\') {
            start = i + 1;
        }
    }
    // if there is no slash, start stays 0 and we get the whole path
    return &path[start];
}

// prints the first 150 characters of a document on one line
// we copy into our own array so doc_texts is not changed
void print_preview(int id) {
    char preview[PREVIEW_LENGTH + 1];
    const char *text = doc_texts[id];
    int i = 0;     // position in the document
    int len = 0;   // how many characters are in preview so far

    while (text[i] != '\0' && len < PREVIEW_LENGTH) {
        char c = text[i];
        if (c == '\n' || c == '\r' || c == '\t') {
            c = ' ';
        }

        // don't add a space at the start or two spaces in a row
        if (c == ' ' && len == 0) {
            // skip it
        } else if (c == ' ' && preview[len - 1] == ' ') {
            // skip it
        } else {
            preview[len] = c;
            len++;
        }
        i++;
    }
    // remove spaces at the end
    while (len > 0 && preview[len - 1] == ' ') {
        len--;
    }
    preview[len] = '\0';

    // if we didn't reach the end of the document, the text was cut so we add "..."
    if (text[i] != '\0') {
        printf("   \"%s...\"\n", preview);
    } else {
        printf("   \"%s\"\n", preview);
    }
}

typedef struct {
    const char *word;   // points to the word stored in the index
    int frequency;
} WordCount;

// shows the 10 most common words in one document as a bar chart
// we only read from the index here, we don't change it
void show_top_words(int id) {
    WordCount top[TOP_WORDS];
    int count = 0;

    // go through every word in the index and look for this document in its list
    // t is a pointer to a struct, so we use -> to get its fields (t->word is the same as (*t).word)
    Term *t = my_index->terms;
    while (t != NULL) {
        // "bg:" words are Chinese pairs only used for searching, so don't show them
        if (strlen(t->word) >= MIN_WORD_LENGTH && strncmp(t->word, "bg:", 3) != 0) {
            Posting *p = t->postings;
            while (p != NULL) {
                if (p->document_id == id) {
                    if (count < TOP_WORDS) {
                        // array not full yet, so just add it
                        top[count].word = t->word;
                        top[count].frequency = p->frequency;
                        count++;
                    } else {
                        // array is full, find the smallest one and replace it if this word is bigger
                        int min_index = 0;
                        for (int i = 1; i < count; i++) {
                            if (top[i].frequency < top[min_index].frequency) {
                                min_index = i;
                            }
                        }
                        if (p->frequency > top[min_index].frequency) {
                            top[min_index].word = t->word;
                            top[min_index].frequency = p->frequency;
                        }
                    }
                }
                p = p->next;
            }
        }
        t = t->next;
    }

    printf("\nTop words in doc%d (%s), words with %d+ letters:\n",
           id, file_name(doc_paths[id]), MIN_WORD_LENGTH);
    if (count == 0) {
        printf("No words found.\n");
        return;
    }

    // sort from highest to lowest (selection sort), same count goes in a-z order
    for (int i = 0; i < count - 1; i++) {
        int best = i;
        for (int j = i + 1; j < count; j++) {
            if (top[j].frequency > top[best].frequency) {
                best = j;
            } else if (top[j].frequency == top[best].frequency) {
                // less than 0 when the first word comes before the second in a-z
                if (strcmp(top[j].word, top[best].word) < 0) {
                    best = j;
                }
            }
        }
        WordCount temp = top[i];
        top[i] = top[best];
        top[best] = temp;
    }

    // find the longest word so all the bars start at the same place
    int width = 0;
    for (int i = 0; i < count; i++) {
        int len = (int)strlen(top[i].word);
        if (len > width) {
            width = len;
        }
    }

    int max_frequency = top[0].frequency;
    for (int i = 0; i < count; i++) {
        // biggest word gets 30 #, the others are scaled down from that
        int bar = top[i].frequency * BAR_WIDTH / max_frequency;
        if (bar < 1) {
            bar = 1;
        }
        // print the word, then add spaces until it is as long as the longest word
        printf("%s ", top[i].word);
        for (int s = (int)strlen(top[i].word); s < width; s++) {
            printf(" ");
        }
        for (int b = 0; b < bar; b++) {
            printf("#");
        }
        printf(" %d\n", top[i].frequency);
    }
}

void view_document(void) {
    int choice;
    int id;

    printf("1. Show full text\n");
    printf("2. Show top %d words (term-frequency summary)\n", TOP_WORDS);
    printf("Choose 1 or 2: ");
    fflush(stdout);
    int read_count = scanf("%d", &choice);   // scanf returns how many values it read
    if (read_count == EOF) {
        return;
    }
    clear_input();
    if (read_count != 1 || (choice != 1 && choice != 2)) {
        printf("Invalid choice.\n");
        return;
    }
    // the top words come from the index, so it has to be built first
    if (choice == 2 && my_index == NULL) {
        printf("The summary uses the index. Please build the index first (option 2).\n");
        return;
    }

    printf("Enter document ID (1-%d): ", total_docs);
    fflush(stdout);
    read_count = scanf("%d", &id);
    if (read_count == EOF) {
        return;
    }
    clear_input();

    if (read_count != 1 || id < 1 || id > total_docs) {
        printf("Invalid document ID.\n");
        return;
    }

    if (choice == 1) {
        printf("%s\n", doc_paths[id]);
        printf("%s\n", doc_texts[id]);
    } else {
        show_top_words(id);
    }
}

#define MAX_QUERY 512
#define MAX_QUERY_WORDS 50
#define TOP_RESULTS 10

char last_query[MAX_QUERY];
Result last_results[TOP_RESULTS];
int last_result_count = 0;
int last_match_count = 0;


// ---------- Linear search (without the index) ----------
// used to compare the speed with the index search

// counts how many times word appears in the text by going through all of it
// words are split the same way as the tokenizer (only letters and numbers)
int count_word_in_text(const char *text, const char *word) {
    // unsigned char because isalnum doesn't work properly with negative char values
    const unsigned char *p = (const unsigned char *)text;
    int count = 0;

    while (*p != '\0') {
        if (!isalnum(*p)) {   // isalnum checks if it is a letter or a number
            p++;
            continue;
        }
        // start of a word, compare it with our word one letter at a time
        const char *w = word;
        while (isalnum(*p) && *w != '\0' && tolower(*p) == (unsigned char)*w) {
            p++;
            w++;
        }
        // it only counts if both words ended at the same time
        // (so "apple" doesn't match "apples")
        if (*w == '\0' && !isalnum(*p)) {
            count++;
        }
        // skip the rest of the word
        while (isalnum(*p)) {
            p++;
        }
    }
    return count;
}

// true if the word only has English letters and numbers
bool is_plain_word(const char *word) {
    for (const unsigned char *p = (const unsigned char *)word; *p != '\0'; p++) {
        if (!isalnum(*p)) {
            return false;
        }
    }
    return true;
}

// Chinese words have no spaces around them, so count_word_in_text can't find them
// for those words, split the text with the same tokenizer as the index and count the matches
int count_word_in_tokens(const char *text, const char *word) {
    char **tokens = NULL;
    size_t n = 0;
    if (!tokenize_multilingual_hybrid(text, &tokens, &n)) {
        return 0;
    }
    int count = 0;
    for (size_t i = 0; i < n; i++) {
        if (strcmp(tokens[i], word) == 0) {
            count++;
        }
    }
    free_tokens(tokens, n);
    return count;
}

// does the same thing as score_word but reads every document instead of using the index
void linear_score_word(const char *word, int tf[], double scores[]) {
    // English words use the fast check, Chinese words use the tokenizer
    bool plain = is_plain_word(word);
    int df = 0;   // number of documents that have the word
    for (int d = 1; d <= total_docs; d++) {
        if (plain) {
            tf[d] = count_word_in_text(doc_texts[d], word);
        } else {
            tf[d] = count_word_in_tokens(doc_texts[d], word);
        }
        if (tf[d] > 0) {
            df++;
        }
    }
    if (df == 0) {
        return;
    }

    double idf = calculate_idf(total_docs, df);
    for (int d = 1; d <= total_docs; d++) {
        if (tf[d] > 0) {
            scores[d] += calculate_bm25(tf[d], doc_lengths[d], avg_length, idf);
        }
    }
}

// does one whole search and returns how many documents matched
// linear = true means search without the index
int run_search(bool linear, const char *words[], size_t word_count,
               QueryMode mode, double scores[], int tf[], Result results[]) {
    // reset scores from the last search
    for (int d = 0; d <= total_docs; d++) {
        scores[d] = 0.0;
    }
    for (size_t i = 0; i < word_count; i++) {
        if (linear) {
            linear_score_word(words[i], tf, scores);
        } else {
            score_word(my_index, words[i], total_docs, doc_lengths, avg_length, scores);
        }
    }
    apply_boolean_filter(my_index, words, word_count, mode, total_docs, scores);
    // rank all documents first, then we only show the top 10 later
    return rank_results(scores, total_docs, results, total_docs);
}

// one search is too fast for clock() to measure (it only counts in 1 ms steps on windows)
// so we run it many times until 0.2 seconds pass and then divide by the number of runs
#define MIN_TIMING_SECONDS 0.2

double time_search(bool linear, const char *words[], size_t word_count,
                   QueryMode mode, double scores[], int tf[],
                   Result results[], long *runs_out) {
    long runs = 0;
    long batch = 1;
    double seconds;
    clock_t start = clock();   // clock() gives the processor time used so far

    while (true) {
        for (long i = 0; i < batch; i++) {
            run_search(linear, words, word_count, mode,
                       scores, tf, results);
        }
        runs += batch;
        seconds = elapsed_seconds(start);
        if (seconds >= MIN_TIMING_SECONDS) {
            break;
        }
        batch *= 2;   // run twice as many next time so we don't check the time too often
    }

    *runs_out = runs;   // pointer so we can also send the number of runs back
    return seconds / runs;
}

bool search_documents(void) {
    char query[MAX_QUERY];
    char original[MAX_QUERY];
    char clean_query[MAX_QUERY];
    char **tokens = NULL;   // made by the tokenizer, freed with free_tokens
    size_t token_count = 0;
    const char *parsed_words[MAX_QUERY_WORDS];
    const char *words[MAX_QUERY_WORDS];

    if (!read_line("Search: ", query, MAX_QUERY)) {
        return false;
    }
    strcpy(original, query);   // keep the query exactly as typed for the report
    QueryMode mode = parse_query_mode(query, clean_query, sizeof(clean_query));
    if (mode == QUERY_INVALID) {
        printf("Mixed AND/OR queries are not supported.\n");
        return false;
    }

    // split the query the same way as the documents (English and Chinese)
    if (!tokenize_multilingual_hybrid(clean_query, &tokens, &token_count)) {
        printf("Not enough memory to search.\n");
        return false;
    }
    if (token_count == 0) {
        free_tokens(tokens, token_count);
        printf("Please enter at least one word.\n");
        return false;
    }

    size_t parsed_word_count = 0;
    // stop at MAX_QUERY_WORDS so the arrays below can't overflow
    for (size_t i = 0; i < token_count && parsed_word_count < MAX_QUERY_WORDS; i++) {
        if (is_stop_word(tokens[i])) {
            continue;   // stop words are not in the index, so don't search for them
        }
        parsed_words[parsed_word_count++] = tokens[i];
    }

    size_t word_count = remove_duplicate_words(
        parsed_words, parsed_word_count, words);
    if (word_count == 0) {
        free_tokens(tokens, token_count);
        printf("Please enter at least one search term.\n");
        return false;
    }

    // calloc is like malloc but sets everything to 0
    double *scores = calloc(total_docs + 1, sizeof(double));
    int *tf = calloc(total_docs + 1, sizeof(int));
    Result *results = malloc(total_docs * sizeof(Result));
    Result *linear_results = malloc(total_docs * sizeof(Result));
    if (scores == NULL || tf == NULL || results == NULL || linear_results == NULL) {
        free(scores);
        free(tf);
        free(results);
        free(linear_results);
        free_tokens(tokens, token_count);
        printf("Not enough memory to search.\n");
        return false;
    }

    // normal search using the index
    int matches = run_search(false, words, word_count, mode,
                             scores, tf, results);
    // show 10 at most
    int shown = matches;
    if (shown > TOP_RESULTS) {
        shown = TOP_RESULTS;
    }

    // linear search should give the same documents in the same order, check that it does
    int linear_matches = run_search(true, words, word_count, mode,
                                    scores, tf, linear_results);
    bool same = (linear_matches == matches);
    for (int i = 0; same && i < matches; i++) {
        if (linear_results[i].document_id != results[i].document_id) {
            same = false;
        }
    }

    strcpy(last_query, original);
    last_match_count = matches;
    last_result_count = shown;
    for (int i = 0; i < shown; i++) {
        last_results[i] = results[i];
    }

    if (shown == 0) {
        printf("No results\n");
    } else {
        printf("Matching documents: %d (showing top %d)\n", matches, shown);
    }
    for (int i = 0; i < shown; i++) {
        int id = last_results[i].document_id;
        printf("%d. doc%d (%s) score %.4f\n", i + 1, id, doc_paths[id], last_results[i].score);
        print_preview(id);
    }

    // time both searches to compare them
    long index_runs;
    long linear_runs;
    last_search_seconds = time_search(false, words, word_count, mode,
                                      scores, tf, results, &index_runs);
    last_linear_seconds = time_search(true, words, word_count, mode,
                                     scores, tf, linear_results, &linear_runs);

    // * 1e6 changes seconds into microseconds (us)
    printf("\nIndex search: %.2f us per search (average of %ld runs)\n",
           last_search_seconds * 1e6, index_runs);
    printf("Linear scan:  %.2f us per search (average of %ld runs)\n",
           last_linear_seconds * 1e6, linear_runs);
    if (same) {
        printf("Linear scan gives the same results: yes\n");
    } else {
        printf("Linear scan gives the same results: NO\n");
    }

    free(results);
    free(linear_results);
    free(tf);
    free(scores);
    free_tokens(tokens, token_count);   // the words pointed into tokens, so free them last
    return true;
}

void save_report(const char *out_path) {
    // "a" adds to the end of the file instead of writing over it, so old searches stay
    FILE *f = fopen(out_path, "a");
    if (f == NULL) {
        printf("Cannot write %s. Check the folder exists (run the program from the project root).\n", out_path);
        return;
    }

    // get the current date and time as text, e.g. 2026-12-06 18:36:36
    char when[64];
    time_t now = time(NULL);
    strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", localtime(&now));

    fprintf(f, "========================================\n");
    fprintf(f, "Saved: %s\n", when);
    fprintf(f, "Query: %s\n", last_query);
    fprintf(f, "Matching documents: %d\n", last_match_count);
    if (last_result_count == 0) {
        fprintf(f, "No results\n");
    }
    for (int i = 0; i < last_result_count; i++) {
        int id = last_results[i].document_id;
        fprintf(f, "%d. doc%d (%s) score %.4f\n", i + 1, id, doc_paths[id], last_results[i].score);
    }
    fprintf(f, "Index search time: %.2f us per search\n", last_search_seconds * 1e6);
    fprintf(f, "Linear scan time:  %.2f us per search\n", last_linear_seconds * 1e6);
    fprintf(f, "\n");
    fclose(f);
    printf("Added to %s\n", out_path);
}

// ---------- Saving and loading the index (persistent index) ----------
#define INDEX_FILE "data/index.txt"
#define DOCS_FILE "data/docs.txt"

// saves the document data that the index needs: how many documents,
// and the length and path of each one (ids are the line order, starting from 1)
// file looks like:   DOCS 3
//                    12 data/doc1.txt
// the length goes first so paths with spaces still work
bool save_documents(const char *path) {
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return false;
    }
    fprintf(f, "DOCS %d\n", total_docs);
    for (int d = 1; d <= total_docs; d++) {
        fprintf(f, "%d %s\n", doc_lengths[d], doc_paths[d]);
    }
    fclose(f);
    return true;
}

// reads docs.txt back, and reads each document's text again from its path
// (the text is needed for viewing, the preview and the linear scan)
// returns false if anything is wrong, then no documents are loaded
bool load_documents(const char *path) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        printf("Cannot open %s\n", path);
        return false;
    }
    free_documents();

    int count;
    if (fscanf(f, "DOCS %d", &count) != 1 || count < 1) {
        printf("%s is not a document file\n", path);
        fclose(f);
        return false;
    }
    fgetc(f);   // skip the '\n' after the count

    char line[MAX_PATH_LEN + 16];   // a bit more than MAX_PATH_LEN because the length is in front
    while (total_docs < count && fgets(line, sizeof(line), f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        int length;
        int used;   // %n tells us how many characters sscanf read, so we know where the path starts
        if (sscanf(line, "%d %n", &length, &used) != 1 || line[used] == '\0') {
            printf("Bad line in %s: %s\n", path, line);
            break;
        }
        const char *doc_path = &line[used];

        if (total_docs == doc_capacity && !grow_document_arrays()) {
            printf("Not enough memory for the documents\n");
            break;
        }
        // the ids in the index depend on the order, so a missing file means the ids would be wrong
        char *text = read_file(doc_path);
        char *copy = malloc(strlen(doc_path) + 1);
        if (text == NULL || copy == NULL) {
            printf("Cannot open %s (it was in the saved index)\n", doc_path);
            free(text);
            free(copy);
            break;
        }
        strcpy(copy, doc_path);

        total_docs++;
        doc_texts[total_docs] = text;
        doc_paths[total_docs] = copy;
        doc_lengths[total_docs] = length;
    }
    fclose(f);

    if (total_docs != count) {
        printf("Only %d of %d documents could be loaded.\n", total_docs, count);
        free_documents();
        return false;
    }
    return true;
}

// option 7
void save_all(void) {
    if (!save_index(my_index, INDEX_FILE)) {
        printf("Cannot write %s. Run the program from the project root.\n", INDEX_FILE);
        return;
    }
    if (!save_documents(DOCS_FILE)) {
        printf("Cannot write %s. Run the program from the project root.\n", DOCS_FILE);
        return;
    }
    printf("Index saved to %s (%d terms, %d postings)\n", INDEX_FILE,
           my_index->term_count, my_index->posting_count);
    printf("Documents saved to %s (%d documents)\n", DOCS_FILE, total_docs);
}

// checks that every document id in the index is one of the loaded documents
// (in case index.txt and docs.txt come from different saves)
bool index_matches_documents(const Index *index) {
    for (const Term *t = index->terms; t != NULL; t = t->next) {
        for (const Posting *p = t->postings; p != NULL; p = p->next) {
            if (p->document_id < 1 || p->document_id > total_docs) {
                return false;
            }
        }
    }
    return true;
}

// option 8
bool load_all(void) {
    // remove the old index and documents first
    if (my_index != NULL) {
        free_index(my_index);
        my_index = NULL;
    }
    free_documents();

    clock_t start = clock();
    my_index = load_index(INDEX_FILE);
    double index_seconds = elapsed_seconds(start);
    if (my_index == NULL) {
        printf("Error: cannot load the index from %s. Save an index first (option 7).\n", INDEX_FILE);
        return false;
    }

    clock_t docs_start = clock();
    bool docs_ok = load_documents(DOCS_FILE);
    double docs_seconds = elapsed_seconds(docs_start);
    if (!docs_ok || !index_matches_documents(my_index)) {
        if (docs_ok) {
            printf("Error: %s and %s do not match. Please save again (option 7).\n", INDEX_FILE, DOCS_FILE);
        }
        free_index(my_index);
        my_index = NULL;
        free_documents();
        return false;
    }

    // avg_length is not saved, so work it out again from the lengths
    long sum = 0;
    for (int d = 1; d <= total_docs; d++) {
        sum += doc_lengths[d];
    }
    avg_length = (double)sum / total_docs;

    printf("Loaded %d documents, %d terms, %d postings\n",
           total_docs, my_index->term_count, my_index->posting_count);
    printf("Index loaded in %.4f seconds (document texts read in %.4f seconds)\n",
           index_seconds, docs_seconds);
    // compare with building, only if the index was built in this run of the program
    if (last_build_seconds > 0.0) {
        printf("Building the index took %.4f seconds", last_build_seconds);
        if (index_seconds > 0.0) {
            printf(", so loading is %.1fx faster", last_build_seconds / index_seconds);
        }
        printf("\n");
    }
    return true;
}

int main(void){
    int user_choice;
    bool loop = true;
    bool doc_loaded = false;
    bool index_built = false;
    bool searched = false;
    char list_path[MAX_PATH_LEN];
    char out_path[MAX_PATH_LEN];

    // load the Chinese word list so Chinese text can be split into words
    // if the file is missing, English search still works the same
    if (!load_chinese_dictionary(CHINESE_DICTIONARY)) {
        printf("Warning: could not load %s, Chinese text will not be split into words.\n",
               CHINESE_DICTIONARY);
    }

    do {
        display_menu();
        printf("Enter the number of the functionality that you want to use:");

        fflush(stdout);

        int read_count = scanf("%d",&user_choice);
        if (read_count == EOF) {   // EOF means there is no more input (e.g. Ctrl+Z)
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
                if (!read_line("List file (Enter for data/collection.txt): ", list_path, MAX_PATH_LEN)) {
                    loop = false;
                    break;
                }
                if (list_path[0] == '\0') {
                    strcpy(list_path, "data/collection.txt");
                }
                if (load_collection(list_path)) {
                    doc_loaded = true;
                    index_built = false;
                    searched = false;
                }
                break;

            case 2:
                if (!doc_loaded){
                    printf("\nBuilding index failed. Please load the document first (option 1).\n");
                } else {
                    printf("\n------------ Building Inverted Index ------------\n");
                    clock_t build_start = clock();
                    index_built = build_index();
                    last_build_seconds = elapsed_seconds(build_start);
                    // old search times don't count anymore after a new index
                    last_search_seconds = -1.0;
                    last_linear_seconds = -1.0;
                    if (index_built) {
                        printf("Index built in %.4f seconds\n", last_build_seconds);
                    }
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
                    print_benchmark(total_docs, my_index, last_build_seconds, last_search_seconds, last_linear_seconds);
                }
                break;

            case 4:
                if (!index_built){
                    printf("\nSearching failed. Please build the index first (option 2).\n");
                } else {
                    printf("\n------------ Search Query ------------\n");
                    if (search_documents()) {
                        searched = true;
                    }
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
                    if (!read_line("Output file (Enter for reports/results.txt): ", out_path, MAX_PATH_LEN)) {
                        loop = false;
                        break;
                    }
                    if (out_path[0] == '\0') {
                        strcpy(out_path, "reports/results.txt");
                    }
                    save_report(out_path);
                }
                break;

            case 7:
                if (!index_built){
                    printf("\nSaving index failed. Please build the index first (option 2).\n");
                } else {
                    printf("\n------------ Saving Index ------------\n");
                    save_all();
                }
                break;

            case 8:
                printf("\n------------ Loading Saved Index ------------\n");
                index_built = load_all();
                doc_loaded = index_built;   // load_all removes the old documents too
                searched = false;
                last_search_seconds = -1.0;
                last_linear_seconds = -1.0;
                break;

            case 9:
                printf("\n------------ Exiting the program ------------\n");
                loop = false;
                break;

            default:
                printf("\nInvalid choice. Choice must be an integer between 1 and 9.\n");
                break;
        }

    } while (loop);

    // free all the memory before the program ends
    if (my_index != NULL) {
        free_index(my_index);
    }
    free_documents();
    free(doc_paths);
    free(doc_texts);
    free(doc_lengths);
    unload_chinese_dictionary();

    return 0;

}
