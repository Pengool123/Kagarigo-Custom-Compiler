#include "simpleTokenizer.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#include "errors.h"
#include "parser.h"
#include "parseTree.h"


static BasicToken tokens[1024];
static size_t tokenIndex = 0;

static const Keyword keywords[] = {
    { L"です", TOK_VAR_END,  NULL },
    { L"だ",   TOK_VAR_END,  NULL },
    { L"する", TOK_ACTION_END, NULL },
    { L"が",   TOK_ASSIGN,   NULL },
    { L"は",   TOK_ASSIGN,   NULL },
    { L"返",   TOK_RETURN,   NULL },
    { L"号",   TOK_VAR_FLOAT, NULL },
    { L"文",   TOK_VAR_STRING, NULL },
    { L"字",   TOK_VAR_CHAR, NULL },
    { L"状",   TOK_VAR_BOOL, NULL },
    { L"実",   TOK_BOOL,     "t" },
    { L"偽",   TOK_BOOL,     "f" },
    { L"の",   TOK_TYPE_ASSIGN, NULL },
    { L"や",   TOK_SINGLE_ARGUMENT_CONNECTOR, NULL },
    { L"し",   TOK_MULTIPLE_ARGUMENT_CONNECTOR, NULL },
    { L"(",    TOK_OPEN_PARENTHESIS, NULL },
    { L")",    TOK_CLOSE_PARENTHESIS, NULL },
    {L"話",    TOK_PRINT, NULL},
    {L"です;", TOK_NEW_LINE, NULL}
};

BasicToken* getTokens(size_t *count) {
    *count = tokenIndex;
    return tokens;
}


//makes basic tokens to make parse tree easier
void simpleTokenize(wchar_t *buffer) {
    wchar_t *curr = buffer;

    //can't switch a string :(
    const Keyword *kw = findKeyword(curr);
    size_t len = wcslen(curr);

    if (kw) {
        addToken(kw->type, kw->value);
    } else if (iswdigit(curr[0])) {
        addToken(TOK_FLOAT, wideToUtf8(curr));
    } else if (len >= 2 && isQuoted(curr, len, L'"', L'"') || isQuoted(curr, len, L'『', L'』')) {
        addToken(TOK_STRING, wideToUtf8(curr));
    } else if (len == 3 && (isQuoted(curr, len, L'\'', L'\'') || isQuoted(curr, len, L'「', L'」'))) {
        addToken(TOK_CHAR, wideToUtf8(curr));
    } else if (len == 1 && prec(curr[0]) > 0) {
        addToken(TOK_OPERATOR, wideToUtf8(curr));
    } else {
        addToken(VAR_NAME, wideToUtf8(curr));
    }
}

void addToken(TokenType type, char *value) {
    BasicToken tempToken = {0};
    tempToken.type = type;

    if (value) {
        switch (type) {
            case TOK_FLOAT:
                tempToken.value.f = strtod(value, NULL);
                free(value);
                break;
            case TOK_STRING:
                tempToken.value.str = (char*)value;
                break;
            case TOK_CHAR:
                tempToken.value.ch = value[1];
                free(value);
                break;
            case TOK_OPERATOR:
                tempToken.value.ch = value[0];
                free(value);
                break;
            case TOK_BOOL:
                tempToken.value.b = value == "t";
                break;
            default:
                tempToken.value.str = (char*)value;
        }
    }
    tokens[tokenIndex++] = tempToken;
}

static char *wideToUtf8(const wchar_t *w) {
    size_t n = wcstombs(NULL, w, 0);      // measure
    if (n == (size_t)-1) return NULL;     // unconvertible character

    char *out = malloc(n + 1);
    if (!out) return NULL;

    wcstombs(out, w, n + 1);
    return out;
}

static const Keyword *findKeyword(const wchar_t *s) {
    for (size_t i = 0; i < sizeof keywords / sizeof *keywords; i++)
        if (wcscmp(s, keywords[i].text) == 0) return &keywords[i];
    return NULL;
}

static int isQuoted(const wchar_t *s, size_t len, wchar_t open, wchar_t close) {
    return len >= 2 && s[0] == open && s[len-1] == close;
}