#include "tokenizer.h"

#include <string.h>

#include "errors.h"
#include "simpleTokenizer.h"
#include "parseTree.h"
#include "tokenHandler.h"

#define OK ((Error){.code = NO_ERROR})

//what's in the .text
static TokenBuild *tokenBuildArr;

//stores variables in .data
static Variable *initVarTokens;

static ParserState parser;

TokenBuild* getTokenBuild(size_t *count) {
    *count = parser.currentTokenIndex;
    return tokenBuildArr;
}

Variable* getVariableList(size_t *count) {
    *count = parser.currentVarIndex;
    return initVarTokens;
}

//convert the basic tokens to actual tokens for the convert.c to use
Error tokenize() {

    free_Tokens();

    //point to the arrays
    parser.tokenBuildArr = tokenBuildArr;
    parser.initVarTokens = initVarTokens;

    //vars for looping
    size_t count = 0;
    BasicToken *basicTokens = getTokens(&count);
    int currentLine = 0;

    for (int i = 0; i < count; i++) {
        BasicToken token = basicTokens[i];

        if (token.type == TOK_VAR_END || token.type == TOK_ACTION_END) {
            //quick error handling handleSemi doesn't have access to
            if (parser.inPara){return (Error){.code = PARENTHESIS_ERROR, .lineNumber = currentLine};}
            if (parser.tempRoot != NULL){return (Error){};}

            Error err = handleSemi(&parser, token.type);
            if (parser.currentRoot != NULL){return (Error){.code = TREE_ERROR, .message = "The tree was not calculated prior to the line ending", .lineNumber = currentLine};}


            if (err.code != NO_ERROR){return err;}
            continue;
        }

        Error err = handleTokenType(token, &parser);
        if (err.code != NO_ERROR){return err;}
    }

    return (Error){.code = NO_ERROR};
}

int varCheck(const char *name) {
    for (int i = 0; i < parser.currentVarIndex; i++) {
        if (strcmp(initVarTokens[i].name,name) == 0) {
            return i;
        }
    }
    return -1;
}

Variable getVariable(const int index) {
    if (index == -1){return (Variable){0};}
    return (initVarTokens[index]);
}

void free_Tokens() {
    for (int i = 0; i < sizeof(tokenBuildArr) / sizeof(tokenBuildArr[0]); i++) {
        if (tokenBuildArr[i].type == TOK_NONE){break;}
        free(tokenBuildArr[i].args);
        free(tokenBuildArr[i].name);
        tokenBuildArr[i].args = NULL;
    }
    free(tokenBuildArr);

    for (int i = 0; i < sizeof(initVarTokens) / sizeof(initVarTokens[0]); i++) {
        if (initVarTokens[i].type == TOK_NONE){break;}
        free(initVarTokens[i].name);
        if (initVarTokens[i].type == ARG_STRING || initVarTokens[i].type == ARG_VAR) {
            free(initVarTokens[i].value.str);
        }
    }
    free(initVarTokens);
}

Error addTokenToArr(TokenBuild token, int *count) {
    TokenBuild *temp = realloc(tokenBuildArr, (*count+1) * sizeof(*tokenBuildArr) );
    if (!temp) {
        return (Error){.code = NOT_ENOUGH_MEMORY, .message = "When adding the token, we ran out of memory"};
    }
    tokenBuildArr = temp;
    tokenBuildArr[*count] = token;
    (*count)++;
    return OK;
}

Error addInitVar(Variable var, int *count) {
    Variable *temp = realloc(initVarTokens, (*count+1) * sizeof(*initVarTokens));
    if (!temp) {
        return (Error){.code = NOT_ENOUGH_MEMORY, .message = "When adding the variable for initialization, we ran out of memory"};
    }
    initVarTokens = temp;
    initVarTokens[*count] = var;
    (*count)++;
    return OK;
}

Error addArgument(TokenBuild *token, Argument arg) {
    Argument *temp = realloc(token->args,sizeof(Argument) * (token->arg_count + 1));
    if (!temp) {
        return (Error){.code = NOT_ENOUGH_MEMORY, .message = "When adding the argument, we ran out of memory"};
    }
    if (token->jpType != JP_VAR){token->arg_count--;}
    temp[token->arg_count] = arg;
    token->args = temp;
    token->arg_count++;
    return OK;
}