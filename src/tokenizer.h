#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stdlib.h>

#include "errors.h"
#include "simpleTokenizer.h"

typedef enum {
    ARG_NONE,
    ARG_STRING,
    ARG_CHAR,
    ARG_FLOAT,
    ARG_BOOL,
    ARG_VAR
} ArgumentType;

typedef enum {
    ASSIGNTYPE_NONE,
    ASSIGNTYPE_SINGLE,
    ASSIGNTYPE_MULTIPLE,
} argumentAssignType;

typedef struct {
    char *name;
    TokenType type;
    bool assigned;
    union {
        char *str;
        char ch;
        float f;
        bool b;
        char *varString; //reference
    }value;
}Variable;

typedef struct {
    ArgumentType type;
    union {
        char *str; //holds either string var or var name
        char ch;
        float f;
        bool b;
        char *var; //clarity sake
    } arg;
} Argument;

typedef enum {
    JP_NONE,
    JP_VAR,
    JP_DOER
} TokJpEq;

typedef struct TokenBuild TokenBuild;

struct TokenBuild{
    TokenType type;
    TokJpEq jpType;
    char *name; //vars only

    Argument *args;
    int arg_count;
};


Error tokenize();
TokenBuild* getTokenBuild(size_t *count);
Variable* getVariableList(size_t *count);
int varCheck(const char *name);
Variable getVariable(const int index);
void free_Tokens();
static void free_token_helper(TokenBuild *token);
static void free_var_helper(Variable *var);
Error addArgument(TokenBuild *token, Argument arg);
Error addTokenToArr(TokenBuild token, int *count);
Error addInitVar(Variable var, int *count);

#endif //TOKENIZER_H
