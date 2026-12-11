#ifndef SIMPLETOKENIZER_H
#define SIMPLETOKENIZER_H

#include "errors.h"
#include <stdbool.h>
#include <wchar.h>

typedef enum {
    TOK_NONE,
    TOK_VAR_END,
    TOK_ACTION_END,
    TOK_RETURN,
    TOK_PRINT,
    TOK_COMMA,
    TOK_ASSIGN,
    VAR_NAME,
    TOK_VAR_REF,
    TOK_OPERATOR,
    TOK_OPEN_PARENTHESIS,
    TOK_CLOSE_PARENTHESIS,
    TOK_FLOAT,
    TOK_VAR_FLOAT,
    TOK_STRING,
    TOK_VAR_STRING,
    TOK_CHAR,
    TOK_VAR_CHAR,
    TOK_BOOL,
    TOK_VAR_BOOL,
    TOK_TYPE_ASSIGN,
    TOK_SINGLE_ARGUMENT_CONNECTOR,
    TOK_MULTIPLE_ARGUMENT_CONNECTOR,
    TOK_NEW_LINE, // Not a token, for error's .currentLine
} TokenType;

typedef struct {
    const wchar_t *text;
    TokenType type;
    const char *value;
} Keyword;

typedef struct {
    TokenType type;
    union {
        char *str;
        char ch;
        float f;
        bool b;
    } value;
} BasicToken;

int getCurrentLine();
void simpleTokenize(wchar_t *buffer);
void addToken(TokenType type, char *value);
BasicToken* getTokens();
static char *wideToUtf8(const wchar_t *w);
static const Keyword *findKeyword(const wchar_t *s);
static int isQuoted(const wchar_t *s, size_t len, wchar_t open, wchar_t close);

#endif
