#include "tokenHandler.h"

#include <stdbool.h>
#include <stdio.h>

#include "parser.h"
#include "tokenizer.h"

#define ERR(st, c, msg) ((Error){ .code = (c), .message = (msg), .lineNumber = (st)->currentLine })
#define OK              ((Error){ .code = NO_ERROR })
#define TRY(expr)       do { Error e_ = (expr); if (e_.code != NO_ERROR) return e_; } while (0)

// Safe even before the first addArgument (args may still be NULL).
static bool argFilled(const ParserState *st) {
    const TokenBuild *tok = &st->currentToken;
    return tok->args != NULL && tok->args[st->currentArgIndex].type != ARG_NONE;
}

static Node **activeRoot(ParserState *st) {
    return st->inPara ? &st->tempRoot : &st->currentRoot;
}

// "x 5" without a '=' is invalid
static Error requireAssign(ParserState *st) {
    if (!st->varAssigning && st->currentToken.name != NULL)
        return ERR(st, ASSIGNING_ERROR, "You must have a '=' to assign a new value to a variable.");
    return OK;
}

// clear the trees if any errors happen
static Error treeFail(ParserState *st, const char *msg) {
    free_tree(st->tempRoot);
    free_tree(st->currentRoot);
    st->tempRoot = st->currentRoot = NULL;
    return ERR(st, PARSE_ERROR, msg);
}

static Error pushNumber(ParserState *st, Node **root, float f) {
    Node *res = add_num(*root, f);
    if (!res) return treeFail(st, "Improper parse tree, do not have 2 numbers in a row");
    *root = res;
    return OK;
}

static Error pushOperator(ParserState *st, char op) {
    Node **root = activeRoot(st);
    Node *res = add_op(*root, op);
    if (!res) return treeFail(st, "Improper parse tree, do not have 2 operators in a row");
    *root = res;
    return OK;
}

static bool endingMatches(const TokenBuild *tok, TokenType basicType) {
    return (tok->jpType == JP_VAR  && basicType == TOK_VAR_END) ||
           (tok->jpType == JP_DOER && basicType == TOK_ACTION_END);
}

// Evaluate whatever expression is left in the tree into one last argument.
static Error flushRoot(ParserState *st) {
    if (!st->currentRoot) return OK;
    Error err = addArgument(&st->currentToken, (Argument){ .type = ARG_FLOAT, .arg.f = eval(st->currentRoot) });
    free_tree(st->currentRoot);
    st->currentRoot = NULL;
    return err;
}

static Error checkAllArgsFilled(ParserState *st) {
    const TokenBuild *tok = &st->currentToken;
    for (int i = 0; i < tok->arg_count; i++) {
        if (tok->args == NULL || tok->args[i].type == ARG_NONE)
            return ERR(st, INVALID_ARGUMENT_ERROR, "Please use all arguments");
    }
    return OK;
}

static void setVariableValue(Variable *var, const Argument *a) {
    switch (a->type) {
        case ARG_BOOL:
            var->value.b = a->arg.b;
            break;
        case ARG_FLOAT:
            var->value.f = a->arg.f;
            break;
        case ARG_STRING:
            var->value.str = a->arg.str;
            break;
        case ARG_CHAR:
            var->value.ch = a->arg.ch;
            break;

        // reference to another var
        default:
            var->value.varString = a->arg.var;
            break;
    }
}

/* Registers a new variable, or adopts the type of an existing one.
 * Sets *inTheDataSection when the variable lives in .data/.bss rather than code. */
static Error registerVariable(ParserState *st, bool *inTheDataSection) {
    TokenBuild *tok = &st->currentToken;

    // can only have 0 or 1 args in a var
    if (tok->arg_count > 1)
        return ERR(st, INVALID_ARGUMENT_ERROR, "The amount of arguments for the variable is incorrect");

    int index = varCheck(tok->name);
    if (index != -1) {
        // already declared: make the token the same type as its reference
        tok->type = getVariable(index).type;
        return OK;
    }

    Variable var = { .name = tok->name, .type = tok->type };
    if (tok->arg_count == 1) {
        var.assigned = true;
        setVariableValue(&var, &tok->args[0]);
    }

    *inTheDataSection = true;
    addInitVar(var, &st->currentVarIndex);
    return OK;
}

static void resetStatement(ParserState *st) {
    st->currentArgIndex = 0;
    st->currentToken    = (TokenBuild){0};
    st->currentRoot     = NULL;
    st->varAssigning    = false;
    st->typeAssigning   = false;
    st->argAssignType   = ASSIGNTYPE_NONE;
    st->inPara          = false;
}

Error handleSemi(ParserState *st, TokenType basicType) {
    TokenBuild *tok = &st->currentToken;

    if (tok->type == TOK_NONE)
        return ERR(st, KEY_WORD_ERROR, "The keyword is not written");

    /* var ending for variables, function ending for actions */
    if (!endingMatches(tok, basicType))
        return ERR(st, ENDING_ERROR, "Please use the correct ending for the action");

    TRY(flushRoot(st));
    TRY(checkAllArgsFilled(st));

    bool inTheDataSection = false;
    if (tok->name != NULL)
        TRY(registerVariable(st, &inTheDataSection));

    /* anything not placed in the data section goes into the code stream */
    if (!inTheDataSection || tok->jpType != JP_VAR) {
        addTokenToArr(*tok, &st->currentTokenIndex);
    }

    resetStatement(st);
    return OK;
}

static TokJpEq keywordJpType(TokenType t) {
    switch (t) {
        case TOK_VAR_FLOAT:
        case TOK_VAR_BOOL:
        case TOK_VAR_STRING:
        case TOK_VAR_CHAR:
            return JP_VAR;
        case TOK_RETURN:
        case TOK_PRINT:
            return JP_DOER;
        default:
            return JP_NONE;
    }
}


static Error handleLiteral(ParserState *st, Argument arg) {
    TRY(requireAssign(st));
    if (argFilled(st)) return ERR(st, ARGUMENT_ERROR, "The argument is already filled, please use a separator");
    return addArgument(&st->currentToken, arg);
}

static Error handleVarReference(ParserState *st, const char *name) {
    if (argFilled(st) && st->argAssignType != ASSIGNTYPE_MULTIPLE) return ERR(st, KEY_WORD_ERROR, "There already exists an argument");

    Variable var = getVariable(varCheck(name));
    if (var.type == TOK_NONE) return ERR(st, INVALID_VARIABLE_ERROR, "Please put a variable that has been initialized");

    //simply have the name
    if (st->currentToken.type == TOK_PRINT) {
        return addArgument(&st->currentToken, (Argument){.type = TOK_VAR_REF, .arg.str = name});
    }
    /* floats collapse into the expression tree */
    if (var.type == TOK_VAR_FLOAT)  return pushNumber(st, activeRoot(st), var.value.f);

    return addArgument(&st->currentToken, (Argument){ .type = TOK_VAR_REF, .arg.var = name });
}

// Either can be a reference or for a var key word
static Error handleVarName(ParserState *st, const char *name) {
    TokenBuild *tok = &st->currentToken;

    // "y = ..." with no keyword validated later
    if (tok->type == TOK_NONE) {
        tok->type   = TOK_VAR_REF;
        tok->jpType = JP_VAR;
        tok->name   = name;
        return OK;
    }

    // Not a reference

    if (tok->jpType == JP_VAR && getVariable(varCheck(name)).type != TOK_NONE)
        return ERR(st, KEY_WORD_ERROR, "This variable is already initialized, no need for a key word.");

    if (!st->typeAssigning && tok->type != TOK_VAR_REF && tok->jpType != JP_DOER)
        return ERR(st, ASSIGNING_ERROR, "please add a 'の' between your variable type and name");

    TRY(requireAssign(st));

    if (st->varAssigning || tok->jpType == JP_DOER)
        return handleVarReference(st, name);

    tok->name = name;
    return OK;
}

static Error handleOpenParen(ParserState *st) {
    if (st->inPara)
        return ERR(st, PARENTHESIS_ERROR, "You must have a closing parenthesis first.");
    st->inPara = true;
    return OK;
}

static Error handleCloseParen(ParserState *st) {
    if (!st->inPara)
        return ERR(st, PARENTHESIS_ERROR, "You must have an opening parenthesis first.");
    TRY(pushNumber(st, &st->currentRoot, eval(st->tempRoot)));
    /* original never freed tempRoot here, so the next '(' reused the old tree */
    free_tree(st->tempRoot);
    st->tempRoot = NULL;
    st->inPara = false;
    return OK;
}

// for y = 0
static Error handleAssign(ParserState *st) {
    if (st->varAssigning)
        return ERR(st, ASSIGNING_ERROR, "You're already assigning a value, remove the '='");
    st->varAssigning = true;
    return OK;
}

// for the custom 'の' for int の y
static Error handleTypeAssign(ParserState *st) {
    if (st->typeAssigning)
        return ERR(st, ASSIGNING_ERROR, "Please only use 'の' once between the variable type and name");
    if (st->currentToken.jpType != JP_VAR)
        return ERR(st, KEY_WORD_ERROR, "The keyword is not written for 'の' to be used");
    st->typeAssigning = true;
    return OK;
}

// Commas for arguments, 2 different ones for JP grammar reasons
// only can have 1 argument, ie no commas
static Error handleSingleConnector(ParserState *st) {
    TokenBuild *tok = &st->currentToken;
    if (tok->type == TOK_NONE)
        return ERR(st, KEY_WORD_ERROR, "Please have the proper keyword before your argument assigner");
    if (argFilled(st))
        return ERR(st, IMPROPER_ARGUMENT_USE_ERROR, "Either use 'し' for multiple arguments, or only have one argument");
    if (st->argAssignType != ASSIGNTYPE_NONE)
        return ERR(st, IMPROPER_ARGUMENT_USE_ERROR, "Another argument assign type is used, be consistent");
    if (tok->jpType != JP_DOER)
        return ERR(st, IMPROPER_TYPE_ERROR, "Do not use comma equivalents for non-function actions");

    st->argAssignType = ASSIGNTYPE_SINGLE;
    tok->arg_count++;
    return OK;
}

//can have commas
static Error handleMultiConnector(ParserState *st) {
    TokenBuild *tok = &st->currentToken;
    if (tok->type == TOK_NONE)
        return ERR(st, KEY_WORD_ERROR, "Please have the proper keyword before your argument assigner");
    if (argFilled(st) && st->argAssignType != ASSIGNTYPE_MULTIPLE)
        return ERR(st, IMPROPER_ARGUMENT_USE_ERROR, "Must have 'し' inbetween arguments like commas");
    if (st->argAssignType == ASSIGNTYPE_SINGLE)
        return ERR(st, IMPROPER_ARGUMENT_USE_ERROR, "Be consistent and only use 'し' or a 'や' for arguments");
    if (tok->jpType != JP_DOER)
        return ERR(st, IMPROPER_TYPE_ERROR, "Do not use comma equivalents for non-function actions");

    if (st->argAssignType == ASSIGNTYPE_MULTIPLE) {
        /* flush the finished expression into an argument, move to the next slot */
        TRY(flushRoot(st));
        st->currentArgIndex++;
    } else {
        st->argAssignType = ASSIGNTYPE_MULTIPLE;
    }
    tok->arg_count++;
    return OK;
}

static Error handleKeyword(ParserState *st, TokenType type) {
    if (st->currentToken.type != TOK_NONE)
        return ERR(st, KEY_WORD_ERROR, "Please only use one key word");
    st->currentToken.type   = type;
    st->currentToken.jpType = keywordJpType(type);
    return OK;
}

Error handleTokenType(BasicToken token, ParserState *st) {
    switch (token.type) {
        case TOK_OPERATOR:
            TRY(requireAssign(st));
            return pushOperator(st, token.value.ch);
        case TOK_FLOAT:
            TRY(requireAssign(st));
            return pushNumber(st, activeRoot(st), token.value.f);

        case TOK_STRING: return handleLiteral(st, (Argument){ .type = ARG_STRING, .arg.str = token.value.str });
        case TOK_CHAR:   return handleLiteral(st, (Argument){ .type = ARG_CHAR,   .arg.ch  = token.value.ch  });
        case TOK_BOOL:   return handleLiteral(st, (Argument){ .type = ARG_BOOL,   .arg.b   = token.value.b   });

        case VAR_NAME:                        return handleVarName(st, token.value.str);
        case TOK_OPEN_PARENTHESIS:            return handleOpenParen(st);
        case TOK_CLOSE_PARENTHESIS:           return handleCloseParen(st);
        case TOK_ASSIGN:                      return handleAssign(st);
        case TOK_TYPE_ASSIGN:                 return handleTypeAssign(st);
        case TOK_SINGLE_ARGUMENT_CONNECTOR:   return handleSingleConnector(st);
        case TOK_MULTIPLE_ARGUMENT_CONNECTOR: return handleMultiConnector(st);

        case TOK_NEW_LINE:
            st->currentLine++;
            break;

        default:                              return handleKeyword(st, token.type);
    }
}