#ifndef ERRORS_H
#define ERRORS_H
#include <stddef.h>

typedef enum {
    ERR, //assume error
    NO_ERROR,
    KEY_WORD_ERROR,     //Either wrong keyword or none when one is needed
    SEMICOLON_ERROR,
    ARGUMENT_ERROR,     //Already filled, i.e didn't use comma to separate
    PARENTHESIS_ERROR,
    INVALID_ARGUMENT_ERROR,     //Wrong amount of arguments for the action
    INVALID_VARIABLE_ERROR,
    INVALID_STR_LEN,
    ASSIGNING_ERROR,    //No '=' for the variable
    PARSE_ERROR,        //Improper parse tree
    ENDING_ERROR,       //Wrong ending
    NOT_ENOUGH_MEMORY,
    TREE_ERROR,
    IMPROPER_ARGUMENT_USE_ERROR,    //JP grammar, used both / used one incorrectly
    IMPROPER_TYPE_ERROR     //A var can't have arguments separators for a do-er, i.e int x = 12,1 is not valid
} ErrorCode;

typedef struct {
    ErrorCode code;
    char *message;
    int lineNumber;
} Error;

#endif //ERRORS_H
