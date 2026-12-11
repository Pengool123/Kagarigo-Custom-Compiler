#ifndef CONVERTER_H
#define CONVERTER_H

#include "simpleTokenizer.h"
#include "tokenizer.h"

void buildFile();
Error convert(TokenBuild token);
Error varInitBuild(Variable var);
static Error buildReturn(TokenBuild token);
static Error buildPrint(TokenBuild token);
static Error buildVarChar(TokenBuild token);
static Error buildVarFloat(TokenBuild token);
static Error buildVarString(TokenBuild token);
static Error buildVarBool(TokenBuild token);

#endif //CONVERTER_H
