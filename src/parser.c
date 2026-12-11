#include "parser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "converter.h"
#include "errors.h"
#include "parseTree.h"
#include "simpleTokenizer.h"
#include "tokenizer.h"

#define OK ((Error){.code = NO_ERROR})

static const wchar_t cutoffChars[] = {L' ', L'(', L')', L'が', L'は', L'だ', L'?', L'の', L'や', L'し'};
static size_t n = sizeof(cutoffChars)/sizeof(cutoffChars[0]);
static wchar_t buffer[256];
static int bufferIndex = 0;
static bool inQuotes = false;
static bool inComment = false;

//parse the file, tokenize it, and convert it to .asm
Error parse(FILE *file) {

    //To read the jp characters
    buffer[0] = L'\0';
    bufferIndex = 0;

    mbstate_t state;
    memset(&state, 0, sizeof state);   // start in the initial shift state

    int c;
    while ((c = fgetc(file)) != EOF) {
        char byte = (char)c;
        wchar_t wc;

        //check if we got a utf-8 character
        size_t result = mbrtowc(&wc, &byte, 1, &state);

        // partial character, state remembers it
        if (result == (size_t)-2) {
            continue;
        }
        // garbage bytes
        if (result == (size_t)-1) {
            fprintf(stderr, "\n[Invalid UTF-8 sequence]\n");
            // forget the partial bytes
            memset(&state, 0, sizeof state);
            continue;
        }

        //valid character

        //we hit a token stopper (white space / semicolon)
        if (wc == L'\n') {
            if (bufferIndex != 0) {
                buffer[bufferIndex] = L'\0';
                simpleTokenize(buffer);
                bufferIndex = 0;
                buffer[0] = L'\0';
                inComment = false; // always stop comments on new line
            }
            continue;
        }

        // file new line, meant for counting the current line
        if (wc == L'\r') {
            simpleTokenize(L"です;"); //impossible to type in
            inComment = false; // always stop comments on new line
            continue;
        }

        // hitting a comment starter / stopper line /* ... */
        if (wc == L'#') {
            inComment = !inComment;
            continue;
        }

        if (inComment){continue;}

        // not in a comment, treat everything as code

        if (wc == L'"') {
            inQuotes = !inQuotes;
        }

        cutoffType cutoff = inCutoff(wc);
        if (cutoff != CUTOFF_NONE && !inQuotes) {
            if (bufferIndex > 0) {
                buffer[bufferIndex] = L'\0';
                simpleTokenize(buffer);
            }

            //if the user wants to do var=1; it is allowed with this
            if (cutoff == CUTOFF_MISC) {
                buffer[0] = wc;
                buffer[1] = L'\0';
                simpleTokenize(buffer);
            }else if (cutoff == CUTOFF_DESU_ENDING) {
                buffer[0] = L'で';
                buffer[1] = L'す';
                buffer[2] = L'\0';
                simpleTokenize(buffer);
            }else if (cutoff == CUTOFF_SURU_ENDING) {
                buffer[0] = L'す';
                buffer[1] = L'る';
                buffer[2] = L'\0';
                simpleTokenize(buffer);
            }
            bufferIndex = 0;
            buffer[0] = L'\0';

        }
        //keep reading the characters until we can fully read the keyword / argument
        else{
            buffer[bufferIndex++] = wc;
        }
    }
    if (bufferIndex != 0) {
        buffer[bufferIndex] = L'\0';
        simpleTokenize(buffer);
        bufferIndex = 0;
    }

    Error err = tokenize();
    if (err.code != NO_ERROR) {return err;}

    //go through each token and make it assembly
    size_t count;
    Variable *variables = getVariableList(&count);
    for (int i = 0; i < count; i++) {
        Error err = varInitBuild(variables[i]);
        if (err.code != NO_ERROR){return err;}
    }

    TokenBuild* tokens = getTokenBuild(&count);
    for (int i = 0; i < count; i++) {
        Error err = convert(tokens[i]);
        if (err.code != NO_ERROR) {return err;}
    }
    return (Error){.code = NO_ERROR};
}

cutoffType inCutoff(const wchar_t wc) {
    if (wc == L' '){return CUTOFF_SPACE;}
    if (wc == L'す') {
        if (bufferIndex > 1 && buffer[bufferIndex-1] == L'で') {
            bufferIndex--;
            return CUTOFF_DESU_ENDING;
        }
        return CUTOFF_NONE;
    }
    if (wc == L'る') {
        if (bufferIndex > 1 && buffer[bufferIndex-1] == L'す') {
            bufferIndex--;
            return CUTOFF_SURU_ENDING;
        }
        return CUTOFF_NONE;
    }
    if (prec((char)wc)){return CUTOFF_MISC;} //operators

    for (size_t i = 0; i < n; i++) {
        if (wc == cutoffChars[i]){return CUTOFF_MISC;}
    }
    return CUTOFF_NONE;
}