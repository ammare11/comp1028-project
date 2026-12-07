
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_SIZE 8192
#define PATH_SIZE 2048

// Check whether a line starts with a Cranfield field marker
static int marker(const char *line, char code) {
    return line[0] == '.' &&
           line[1] == code &&
           (line[2] == '\0' ||
            isspace((unsigned char)line[2]));
}

// Convert Cranfield documents into individual text files
static int convert_docs(
    const char *input_path,
    const char *output_dir,
    const char *list_path
) {
    FILE *src = fopen(input_path, "r");

    if (src == NULL) {
        perror(input_path);
        return -1;
    }

    FILE *list = fopen(list_path, "w");

    if (list == NULL) {
        perror(list_path);
        fclose(src);
        return -1;
    }

    FILE *out = NULL;
    char line[LINE_SIZE];
    char path[PATH_SIZE];

    int documents = 0;
    char section = 0;

    while (fgets(line, sizeof(line), src) != NULL) {

        // A new document starts at .I
        if (marker(line, 'I')) {

            int id;

            if (sscanf(line + 2, "%d", &id) != 1 ||
                id < 1 || id > 9999) {
                fprintf(stderr, "Invalid document ID\n");
                goto error;
            }

            if (out != NULL) {
                if (fclose(out) != 0) {
                    out = NULL;
                    goto error;
                }
                out = NULL;
            }

            // Keep original Cranfield document ID
            int n = snprintf(
                path,
                sizeof(path),
                "%s/doc_%04d.txt",
                output_dir,
                id
            );

            if (n < 0 || (size_t)n >= sizeof(path)) {
                fprintf(stderr, "Output path too long\n");
                goto error;
            }

            out = fopen(path, "w");

            if (out == NULL) {
                perror(path);
                goto error;
            }

            fprintf(list, "%s\n", path);

            documents++;
            section = 0;

        } else if (marker(line, 'T')) {

            // Document title
            section = 'T';

        } else if (marker(line, 'W')) {

            // Main document text
            section = 'W';

        } else if (marker(line, 'A') ||
                   marker(line, 'B')) {

            // Skip author and bibliography information
            section = 0;

        } else if (out != NULL &&
                  (section == 'T' || section == 'W')) {

            fputs(line, out);
        }
    }

    if (ferror(src)) {
        goto error;
    }

    if (out != NULL && fclose(out) != 0) {
        out = NULL;
        goto error;
    }

    fclose(list);
    fclose(src);

    return documents;

error:
    if (out != NULL) fclose(out);
    fclose(list);
    fclose(src);
    return -1;
}

// Convert Cranfield queries into a query ID and text list
static int convert_queries(
    const char *input_path,
    const char *output_path
) {
    FILE *src = fopen(input_path, "r");

    if (src == NULL) {
        perror(input_path);
        return -1;
    }

    FILE *out = fopen(output_path, "w");

    if (out == NULL) {
        perror(output_path);
        fclose(src);
        return -1;
    }

    char line[LINE_SIZE];
    int queries = 0;
    int have_query = 0;
    char section = 0;

    while (fgets(line, sizeof(line), src) != NULL) {

        if (marker(line, 'I')) {

            int id;

            if (sscanf(line + 2, "%d", &id) != 1 ||
                id < 1) {
                fprintf(stderr, "Invalid query ID\n");
                goto error;
            }

            if (have_query) {
                fputc('\n', out);
            }

            queries++;
            
            fprintf(out, "%d\t", id);
            
            have_query = 1;
            section = 0;

        } else if (marker(line, 'W')) {

            section = 'W';

        } else if (have_query && section == 'W') {

            // Write each query on one line
            for (size_t i = 0; line[i] != '\0'; i++) {

                char c = line[i];

                if (c == '\r' ||
                    c == '\n' ||
                    c == '\t') {
                    c = ' ';
                }

                fputc(c, out);
            }

            fputc(' ', out);
        }
    }

    if (have_query) {
        fputc('\n', out);
    }

    if (ferror(src)) {
        goto error;
    }

    fclose(out);
    fclose(src);

    return queries;

error:
    fclose(out);
    fclose(src);
    return -1;
}

int main(int argc, char *argv[]) {

    if (argc != 6) {

        fprintf(stderr,
            "Usage: %s documents queries output_folder "
            "doclist.txt queries.tsv\n",
            argv[0]
        );

        return 1;
    }

    int documents = convert_docs(
        argv[1],
        argv[3],
        argv[4]
    );

    if (documents < 0) {
        return 1;
    }

    int queries = convert_queries(
        argv[2],
        argv[5]
    );

    if (queries < 0) {
        return 1;
    }

    printf("Converted %d documents\n", documents);
    printf("Converted %d queries\n", queries);

    return 0;
}
