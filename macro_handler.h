#ifndef MACRO_HANDLER_H
#define MACRO_HANDLER_H

#include <stdio.h>

#define MAX_MACROS 256
#define MAX_NAME_LEN 128
#define MAX_VAL_LEN 1024
#define MAX_PARAMS 16
#define MAX_PARAM_LEN 64

typedef struct {
    char name[MAX_NAME_LEN];
    char value[MAX_VAL_LEN];
    int is_func;
    int param_count;
    char params[MAX_PARAMS][MAX_PARAM_LEN];
} Macro;
void process_macros(FILE *in, FILE *out);

#endif
