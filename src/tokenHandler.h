#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

#include "errors.h"
#include "parseTree.h"
#include "tokenizer.h"

typedef struct {
    // per-statement state (reset by handleSemi)
    TokenBuild          currentToken;
    Node               *currentRoot;
    Node               *tempRoot;
    int                 currentArgIndex;
    bool                inPara;
    bool                varAssigning;
    bool                typeAssigning;
    argumentAssignType  argAssignType;

    // whole-file state
    int                 currentLine;
    int                 ifStatementCount;
    bool                initIf;

    // output arrays, owned by the caller
    Variable           *initVarTokens;
    int                 currentVarIndex;
    TokenBuild         *tokenBuildArr;
    int                 currentTokenIndex;
} ParserState;

Error handleTokenType(BasicToken token, ParserState *st);
Error handleSemi(ParserState *st, TokenType basicType);

#endif