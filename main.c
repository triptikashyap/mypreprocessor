#include "preprocessor.h"
#include "comment_removal.h"
#include "file_inclusion.h"
#include "macro_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void build_output_filename(const char *input, char *output, size_t max_len) {
    strncpy(output, input, max_len - 1);
    output[max_len - 1] = '\0';

    char *dot = strrchr(output, '.');
    if (dot && strcmp(dot, ".c") == 0) {
        strcpy(dot, ".i");
    } else if (strlen(output) + 2 < max_len) {
        strcat(output, ".i");
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <inputfile.c>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *input_path = argv[1];
    char output_path[MAX_PATH_LEN];
    build_output_filename(input_path, output_path, sizeof(output_path));

    FILE *in = fopen(input_path, "r");
    if (!in) {
        perror("Error opening input file");
        return EXIT_FAILURE;
    }

    /* Stage 1: Remove comments */
    FILE *tmp1 = tmpfile();
    if (!tmp1) {
        perror("Error creating temporary file");
        fclose(in);
        return EXIT_FAILURE;
    }
    remove_comments(in, tmp1);
    fclose(in);
    rewind(tmp1);

    /* Stage 2: Expand #include directives */
    FILE *tmp2 = tmpfile();
    if (!tmp2) {
        perror("Error creating temporary file");
        fclose(tmp1);
        return EXIT_FAILURE;
    }
    if (process_includes(tmp1, tmp2, 0) != 0) {
        fclose(tmp1);
        fclose(tmp2);
        return EXIT_FAILURE;
    }
    fclose(tmp1);
    rewind(tmp2);

    /* Stage 3: Remove comments from newly included files */
    FILE *tmp3 = tmpfile();
    if (!tmp3) {
        perror("Error creating temporary file");
        fclose(tmp2);
        return EXIT_FAILURE;
    }
    remove_comments(tmp2, tmp3);
    fclose(tmp2);
    rewind(tmp3);

    /* Stage 4: Handle #define macros */
    FILE *out = fopen(output_path, "w");
    if (!out) {
        perror("Error creating output file");
        fclose(tmp3);
        return EXIT_FAILURE;
    }
    process_macros(tmp3, out);

    fclose(tmp3);
    fclose(out);

    printf("Preprocessing complete. Output written to %s\n", output_path);
    return EXIT_SUCCESS;
}
