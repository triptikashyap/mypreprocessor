#include "macro_handler.h"
#include "preprocessor.h"
#include <string.h>
#include <ctype.h>

static Macro macros[MAX_MACROS];
static int macro_count = 0;

static int is_ident_start(int c) {
    return isalpha((unsigned char)c) || c == '_';
}

static int is_ident_char(int c) {
    return isalnum((unsigned char)c) || c == '_';
}

static void trim_trailing_newline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static int find_macro(const char *name) {
    for (int i = macro_count - 1; i >= 0; i--) {
        if (strcmp(macros[i].name, name) == 0) return i;
    }
    return -1;
}

static void add_macro_from_line(const char *line) {
    if (macro_count >= MAX_MACROS) return;

    const char *p = line;
    while (isspace((unsigned char)*p)) p++;
    p += 7; /* skip "#define" */
    while (isspace((unsigned char)*p)) p++;

    Macro m;
    memset(&m, 0, sizeof(m));

    /* Parse macro name */
    size_t i = 0;
    while (is_ident_char(*p) && i < MAX_NAME_LEN - 1) {
        m.name[i++] = *p++;
    }
    m.name[i] = '\0';
    if (i == 0) return;

    /* Function-like macro if '(' immediately follows name (no whitespace) */
    if (*p == '(') {
        m.is_func = 1;
        p++;
        while (*p && *p != ')') {
            while (isspace((unsigned char)*p)) p++;
            if (*p == ')') break;

            size_t j = 0;
            while (is_ident_char(*p) && j < MAX_PARAM_LEN - 1) {
                m.params[m.param_count][j++] = *p++;
            }
            m.params[m.param_count][j] = '\0';
            if (j > 0 && m.param_count < MAX_PARAMS) {
                m.param_count++;
            }
            while (isspace((unsigned char)*p)) p++;
            if (*p == ',') p++;
        }
        if (*p == ')') p++;
    }

    /* Skip whitespace before replacement text */
    while (isspace((unsigned char)*p)) p++;

    strncpy(m.value, p, MAX_VAL_LEN - 1);
    m.value[MAX_VAL_LEN - 1] = '\0';
    trim_trailing_newline(m.value);

    macros[macro_count++] = m;
}

static void expand_func_macro(const Macro *m, char args[][MAX_VAL_LEN], int arg_count, char *dest, size_t dest_size) {
    const char *p = m->value;
    size_t d = 0;

    while (*p && d < dest_size - 1) {
        if (is_ident_start(*p)) {
            char ident[MAX_NAME_LEN];
            size_t i = 0;
            while (is_ident_char(*p) && i < MAX_NAME_LEN - 1) {
                ident[i++] = *p++;
            }
            ident[i] = '\0';

            int replaced = 0;
            for (int k = 0; k < m->param_count && k < arg_count; k++) {
                if (strcmp(ident, m->params[k]) == 0) {
                    size_t alen = strlen(args[k]);
                    if (d + alen < dest_size - 1) {
                        strcpy(&dest[d], args[k]);
                        d += alen;
                    }
                    replaced = 1;
                    break;
                }
            }
            if (!replaced) {
                size_t ilen = strlen(ident);
                if (d + ilen < dest_size - 1) {
                    strcpy(&dest[d], ident);
                    d += ilen;
                }
            }
        } else {
            dest[d++] = *p++;
        }
    }
    dest[d] = '\0';
}

static void substitute_line(const char *src, char *dest, size_t dest_size) {
    const char *p = src;
    size_t d = 0;
    int in_string = 0, in_char = 0;

    while (*p && d < dest_size - 1) {
        if (in_string) {
            dest[d++] = *p;
            if (*p == '\\' && *(p + 1)) {
                p++;
                dest[d++] = *p;
            } else if (*p == '"') {
                in_string = 0;
            }
            p++;
            continue;
        }
        if (in_char) {
            dest[d++] = *p;
            if (*p == '\\' && *(p + 1)) {
                p++;
                dest[d++] = *p;
            } else if (*p == '\'') {
                in_char = 0;
            }
            p++;
            continue;
        }

        if (*p == '"') {
            in_string = 1;
            dest[d++] = *p++;
        } else if (*p == '\'') {
            in_char = 1;
            dest[d++] = *p++;
        } else if (is_ident_start(*p)) {
            char ident[MAX_NAME_LEN];
            size_t i = 0;
            while (is_ident_char(*p) && i < MAX_NAME_LEN - 1) {
                ident[i++] = *p++;
            }
            ident[i] = '\0';

            int idx = find_macro(ident);
            if (idx >= 0) {
                Macro *m = &macros[idx];
                if (!m->is_func) {
                    size_t vlen = strlen(m->value);
                    if (d + vlen < dest_size - 1) {
                        strcpy(&dest[d], m->value);
                        d += vlen;
                    }
                } else {
                    const char *q = p;
                    while (isspace((unsigned char)*q)) q++;
                    if (*q == '(') {
                        q++;
                        char args[MAX_PARAMS][MAX_VAL_LEN];
                        int arg_count = 0;
                        int paren_depth = 0;
                        size_t a = 0;
                        args[0][0] = '\0';

                        while (*q && arg_count < MAX_PARAMS) {
                            if (*q == '(') paren_depth++;
                            else if (*q == ')') {
                                if (paren_depth == 0) {
                                    args[arg_count][a] = '\0';
                                    if (a > 0 || arg_count > 0) arg_count++;
                                    q++;
                                    break;
                                }
                                paren_depth--;
                            } else if (*q == ',' && paren_depth == 0) {
                                args[arg_count][a] = '\0';
                                arg_count++;
                                a = 0;
                                q++;
                                while (isspace((unsigned char)*q)) q++;
                                continue;
                            }
                            if (a < MAX_VAL_LEN - 1) args[arg_count][a++] = *q;
                            q++;
                        }

                        char expanded[MAX_LINE_LEN];
                        expand_func_macro(m, args, arg_count, expanded, sizeof(expanded));
                        size_t elen = strlen(expanded);
                        if (d + elen < dest_size - 1) {
                            strcpy(&dest[d], expanded);
                            d += elen;
                        }
                        p = q;
                    } else {
                        size_t ilen = strlen(ident);
                        if (d + ilen < dest_size - 1) {
                            strcpy(&dest[d], ident);
                            d += ilen;
                        }
                    }
                }
            } else {
                size_t ilen = strlen(ident);
                if (d + ilen < dest_size - 1) {
                    strcpy(&dest[d], ident);
                    d += ilen;
                }
            }
        } else {
            dest[d++] = *p++;
        }
    }
    dest[d] = '\0';
}

void process_macros(FILE *in, FILE *out) {
    char line[MAX_LINE_LEN];
    char out_line[MAX_LINE_LEN];
    macro_count = 0;

    while (fgets(line, sizeof(line), in)) {
        const char *p = line;
        while (isspace((unsigned char)*p)) p++;

        if (strncmp(p, "#define", 7) == 0 && isspace((unsigned char)p[7])) {
            add_macro_from_line(p);
            continue; /* remove #define line from output */
        }

        substitute_line(line, out_line, sizeof(out_line));
        fputs(out_line, out);
    }
}
