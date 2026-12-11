#ifndef PARSER_H
#define PARSER_H
#include <stdio.h>

#include "errors.h"

typedef enum {
    CUTOFF_NONE,
    CUTOFF_SPACE,
    CUTOFF_MISC, //mostly 1 letter cutoffs
    CUTOFF_DESU_ENDING,
    CUTOFF_SURU_ENDING
}cutoffType;

    void addCodeLine(const char *line);
    cutoffType inCutoff(const wchar_t wc);

    Error parse(FILE *file);

#endif //PARSER_H
