#include "file_inclusion.h"
#include "preprocessor.h"
#include <string.h>
#include <ctype.h>

#define MAX_INCLUDE_DEPTH 16

static FILE *open_include_file(const char *filename, int is_angle) {
    FILE *fp = NULL;
    char path[MAX_PATH_LEN];

    if (!is_angle) {
        fp = fopen(filename, "r");
        if (fp) return fp;
    }

    /* Check current directory first even for <file> (useful for local tests) */
    fp = fopen(filename, "r");
    if (fp) return fp;

    /* Check standard Unix include directory */
    snprintf(path, sizeof(path), "/usr/include/%s", filename);
    fp = fopen(path, "r");
    if (fp) return fp;

    snprintf(path, sizeof(path), "/usr/local/include/%s", filename);
    return fopen(path, "r");
}

static int parse_include_line(const char *line, char *filename, size_t max_len, int *is_angle) {
    const char *p = line;
    while (isspace((unsigned char)*p)) p++;
    if (strncmp(p, "#include", 8) != 0) return 0;
    p += 8;
    while (isspace((unsigned char)*p)) p++;

    char end_char;
    if (*p == '<') {
        *is_angle = 1;
        end_char = '>';
    } else if (*p == '"') {
        *is_angle = 0;
        end_char = '"';
    } else {
        return 0;
    }
    p++;

    size_t i = 0;
    while (*p && *p != end_char && i < max_len - 1) {
        filename[i++] = *p++;
    }
    filename[i] = '\0';
    return (*p == end_char && i > 0);
}

int process_includes(FILE *in, FILE *out, int depth) {
    char line[MAX_LINE_LEN];
    char filename[MAX_PATH_LEN];
    int is_angle = 0;

    if (depth > MAX_INCLUDE_DEPTH) {
        fprintf(stderr, "Error: Maximum #include recursion depth exceeded.\n");
        return -1;
    }

    while (fgets(line, sizeof(line), in)) {
        if (parse_include_line(line, filename, sizeof(filename), &is_angle)) {
            FILE *inc = open_include_file(filename, is_angle);
            if (!inc) {
                fprintf(stderr, "Warning: Could not open included file '%s'\n", filename);
                fputs(line, out); /* leave directive intact if not found */
                continue;
            }
            if (process_includes(inc, out, depth + 1) != 0) {
                fclose(inc);
                return -1;
            }
            fputc('\n', out);
            fclose(inc);
        } else {
            fputs(line, out);
        }
    }
    return 0;
}
