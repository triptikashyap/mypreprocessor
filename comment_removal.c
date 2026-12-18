#include "comment_removal.h"

void remove_comments(FILE *in, FILE *out) {
    int c, next;
    int in_string = 0;
    int in_char = 0;

    while ((c = fgetc(in)) != -1) {
        if (in_string) {
            fputc(c, out);
            if (c == '\\') {
                next = fgetc(in);
                if (next != -1) fputc(next, out);
            } else if (c == '"') {
                in_string = 0;
            }
            continue;
        }

        if (in_char) {
            fputc(c, out);
            if (c == '\\') {
                next = fgetc(in);
                if (next != -1) fputc(next, out);
            } else if (c == '\'') {
                in_char = 0;
            }
            continue;
        }

        if (c == '"') {
            in_string = 1;
            fputc(c, out);
        } else if (c == '\'') {
            in_char = 1;
            fputc(c, out);
        } else if (c == '/') {
            next = fgetc(in);
            if (next == '/') {
                /* Single-line comment: skip until newline */
                while ((c = fgetc(in)) != -1 && c != '\n');
                if (c == '\n') fputc('\n', out);
            } else if (next == '*') {
                /* Multi-line comment: skip until */
                int prev = 0;
                while ((c = fgetc(in)) != -1) {
                    if (prev == '*' && c == '/') break;
                    if (c == '\n') fputc('\n', out); /* preserve line numbers */
                    prev = c;
                }
            } else {
                fputc(c, out);
                if (next != -1) ungetc(next, in);
            }
        } else {
            fputc(c, out);
        }
    }
}
