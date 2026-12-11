#include "converter.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "errors.h"
#include "parser.h"
#include "simpleTokenizer.h"

#define OK ((Error){ .code = NO_ERROR })

#define VARS_BUFFER 4096
static const char *start = ".globl main\n";
static const char *readOnly = ".section .rodata\n"
                              "floatFmt:\t.asciz \" %f \"\n"
                              "byteFmt:\t.asciz \" %b \"\n"
                              "stringFmt:\t.asciz \"%s\"\n"
                              "charFmt:\t.asciz \"%c\"\n"
                              "newlineFmt:\t.asciz \"\\n\"\n";

static char vars[VARS_BUFFER] = "\n.section .data\n";
static char buffer[VARS_BUFFER] = "\n.section .bss\n"
                                  "stringTemp:\t.skip 64\n"
                                  "floatTemp:\t.skip 4\n";

#define ASSEMBLY_CAP 65536
static char assembly[ASSEMBLY_CAP]="\n.section .text\nmain:\n"
                                   "\tsub $8, %rsp\n\n";

void addVarsLine(const char *line) {
    strncat(vars,line,VARS_BUFFER);
}

void addBufferLine(const char *line) {
    strncat(buffer,line,VARS_BUFFER);
}

void addCodeLine(const char *line) {
    strncat(assembly, line, ASSEMBLY_CAP);
}

uint32_t floatToHex(float f) {
    uint32_t bits;
    memcpy(&bits, &f, sizeof(bits));
    return bits;
}

void buildFile(const char *filename) {
    char line[256];
    char name[256];
    strncpy(name, filename, sizeof(name) - 1);
    name[sizeof(name) - 1] = '\0';
    char *dot = strrchr(name, '.');
    if (dot) *dot = '\0';
    snprintf(line, sizeof(line), "../output/%s.asm", name);

    FILE *file = fopen(line, "a");
    if (file == NULL) {
        perror("fopen");
        return;
    }

    fputs(start, file);
    fputs(readOnly, file);
    fputs(vars, file);
    fputs(buffer, file);
    fputs(assembly, file);

    fclose(file);
}

Error varInitBuild(Variable var) {
    char line[64];
    switch (var.type) {
        case TOK_VAR_BOOL:
            if (var.assigned) {
                snprintf(line, sizeof(line), "%s:\t.byte %d\n", var.name, var.value.b);
                addVarsLine(line);
                break;
            }
            snprintf(line, sizeof(line), "%s:\t.skip 1\n", var.name);
            addBufferLine(line);
            break;
        case TOK_VAR_CHAR:
            if (var.assigned) {
                snprintf(line, sizeof(line), "%s:\t.byte \'%c\'\n", var.name, var.value.ch);
                addVarsLine(line);
                break;
            }
            snprintf(line, sizeof(line), "%s:\t.skip 1\n", var.name);
            addBufferLine(line);
            break;
        case TOK_VAR_FLOAT:
            if (var.assigned) {
                snprintf(line, sizeof(line), "%s:\t.float %f\n", var.name, var.value.f);
                addVarsLine(line);
                break;
            }
            snprintf(line, sizeof(line), "%s:\t.skip 4\n", var.name);
            addBufferLine(line);
            break;
        case TOK_VAR_STRING:
            if (var.assigned) {
                snprintf(line, sizeof(line), "%s:\t.asciz %s\n", var.name, var.value.str);
                addVarsLine(line);
                break;
            }
            snprintf(line, sizeof(line), "%s:\t.skip 64\n", var.name);
            addBufferLine(line);
            break;
        //not a valid var type
        default:
            snprintf(line, sizeof(line), "The variable type is not allowed for variable named %s", var.name);
            return (Error){.code = INVALID_ARGUMENT_ERROR, .message = line};
    }

    return OK;
}

Error convert(TokenBuild token) {

    //what functions to go to
    switch (token.type) {
        case TOK_RETURN:
            return buildReturn(token);
        case TOK_PRINT:
            return buildPrint(token);
        case TOK_VAR_CHAR:
            return buildVarChar(token);
        case TOK_VAR_FLOAT:
            return buildVarFloat(token);
        case TOK_VAR_STRING:
            return buildVarString(token);
        case TOK_VAR_BOOL:
            return buildVarBool(token);
        default:
            char msg[64];
            snprintf(msg, sizeof(msg),"The current token {%d} does not have a conversion", token.type);
            return (Error){.code = KEY_WORD_ERROR, .message = msg};
    }
}

static Error buildReturn(TokenBuild token) {
    if (token.arg_count > 2) {
        return (Error){.code = ARGUMENT_ERROR, .message = "Wrong amount of arguments for return"};
    }

    if (token.arg_count != 0) {
        char line[64];
        if (token.args[0].type == ARG_FLOAT) {
            snprintf(line, sizeof(line), "\tmov $%ld, %%eax\n", (long)token.args[0].arg.f);
        //references a var
        } else {
            const Variable temp = getVariable(varCheck(token.args[0].arg.var));
            if (temp.type != TOK_VAR_FLOAT) {return (Error){.code = INVALID_ARGUMENT_ERROR, .message = "Return statments can only take numbers"};}
            snprintf(line, sizeof(line), "cvttss2si %s(%%rip), %%edi\n", temp.name);
        }
        addCodeLine(line);
    }else {
        addCodeLine("\txor %eax, %eax\n");
    }
    addCodeLine("\tadd $8, %rsp\n\tret\n");

    return OK;
}


static Error buildPrint(TokenBuild token) {
    char line[256];
    const char *newLine = "# make a new line\n\tlea newlineFmt(%rip), %rdi\n"
    "\txor %eax, %eax\n"
    "\tcall printf@PLT\n\n";

    const char *printCall = "\tcall printf@PLT\n\n";

    const char *stringPrint1 = "# Printing string\n\tlea stringFmt(%rip), %rdi\n";
    const char *stringPrint3 = "\txor %eax, %eax\n";

    const char *floatPrint1 = "# print the float\n\tlea floatFmt(%rip), %rdi\n";
    const char *floatPrint3 = "\tmov $1, %eax\n";

    char *name;

    //go through each argument and print it out
    for (int i = 0; i < token.arg_count; i++) {
        if (token.args == NULL){return (Error){.message = "1"};}
        Variable currentVariable = {0};
        TokenType type = token.args[i].type;

        if (type == ARG_VAR || type == TOK_VAR_REF) {
            currentVariable = getVariable(varCheck(token.args[i].arg.var));
            if (currentVariable.type == TOK_NONE){return (Error){.message = "2"};}
        }

        if (type == ARG_STRING || currentVariable.type == TOK_VAR_STRING) {

            if (type == ARG_STRING) {
                //in the assembly, build the tempString for printf
                TokenBuild tempTok = {
                    .name = "stringTemp",
                    .type = TOK_VAR_STRING,
                    .arg_count = 1,
                    };
                addArgument(&tempTok, token.args[i]);
                buildVarString(tempTok);
                name = "stringTemp";
            } else {
                name = currentVariable.name;
            }

            //print the string var
            addCodeLine(stringPrint1);
            snprintf(line, sizeof(line), "\tlea %s(%%rip), %%rsi\n", name);
            addCodeLine(line);
            addCodeLine(stringPrint3);

        } else if (type == ARG_FLOAT || currentVariable.type == TOK_VAR_FLOAT) {
            if (type == ARG_FLOAT) {
                //move into temp and print it
                TokenBuild tempTok = {
                    .name = "floatTemp",
                    .type = TOK_VAR_FLOAT,
                    .arg_count = 1,
                };
                addArgument(&tempTok, token.args[i]);
                buildVarFloat(tempTok);
                name = "floatTemp";
            }else {
                name = currentVariable.name;
            }

            addCodeLine(floatPrint1);
            snprintf(line, sizeof(line), "\tmovss %s(%%rip), %%xmm0\n", name);
            addCodeLine(line);
            addCodeLine("\tcvtss2sd %xmm0, %xmm0\n"); // loads the full 8 bytes
            addCodeLine(floatPrint3);

        } else if (type == ARG_CHAR || currentVariable.type == TOK_VAR_CHAR) {
            if (type == ARG_CHAR) {
                addCodeLine("# Print the character\n\tlea charFmt(%rip), %rdi\n");
                snprintf(line, sizeof(line), "\tmov $%d, %%esi\n", (unsigned char)token.args[i].arg.ch);
                addCodeLine(line);
                addCodeLine("\txor %eax, %eax\n");
            }else {
                addCodeLine("# Print the character\n\tlea charFmt(%rip), %rdi\n");
                snprintf(line, sizeof(line), "\tmovzbl %s(%%rip), %%esi\n", currentVariable.name);
                addCodeLine(line);
                addCodeLine("\txor %eax, %eax\n");
            }
        } else if (type == ARG_BOOL || currentVariable.type == TOK_VAR_BOOL) {
            //string out the true or false
            Argument tempArgument = {
                .type = ARG_STRING
            };
            TokenBuild tempTok = {
                .name = "stringTemp",
                .type = TOK_VAR_STRING,
                .arg_count = 1,
                };
            //which string to use
            if (type == ARG_BOOL) {
                tempArgument.arg.str = token.args[i].arg.b ? "\"true\"" : "\"false\"";
            } else {
                tempArgument.arg.str = currentVariable.value.b ? "\"true\"" : "\"false\"";
            }
            //pretty much the same as string print
            addArgument(&tempTok, tempArgument);
            buildVarString(tempTok);
            name = "stringTemp";

            //print the string var
            addCodeLine(stringPrint1);
            snprintf(line, sizeof(line), "\tlea %s(%%rip), %%rsi\n", name);
            addCodeLine(line);
            addCodeLine(stringPrint3);
        }
        addCodeLine(printCall);
    }
    addCodeLine(newLine);
    
    return OK;
}

//FOR ALL BUILDS, ASSUME NO REFERENCE ONLY THE VALUE ITSELF
//^^^ Don't forget @me and use TOK_...

static Error buildVarChar(TokenBuild token) {
    char line[256];
    if (token.name == NULL || token.arg_count != 1 || token.args[0].type != ARG_CHAR) {
        snprintf(line, sizeof(line), "%s: Invalid way of making the variable", token.name);
        return (Error){.code = INVALID_VARIABLE_ERROR, .message = line};
    }
    snprintf(line, sizeof(line), "\tmovb $\'%c\', %s(%%rip)\n\n", token.args[0].arg.ch, token.name);
    addCodeLine(line);
    return OK;
}

static Error buildVarFloat(TokenBuild token) {
    char line[256];
    if (token.name == NULL || token.arg_count != 1 || token.args[0].type != ARG_FLOAT) {
        snprintf(line, sizeof(line), "%s: Invalid way of making the variable", token.name);
        return (Error){.code = INVALID_VARIABLE_ERROR, .message = line};
    }
    snprintf(line, sizeof(line), "\tmovl $0x%x, %s(%%rip)\n\n", floatToHex(token.args[0].arg.f), token.name);
    addCodeLine(line);
    return OK;
}

static Error buildVarString(TokenBuild token) {
    char line[256];
    if (token.name == NULL || token.arg_count != 1|| token.args[0].type != ARG_STRING) {
        snprintf(line, sizeof(line), "%s: Invalid way of making the variable", token.name);
        return (Error){.code = INVALID_VARIABLE_ERROR, .message = line};
    }
    const char *s = token.args[0].arg.str;
    size_t len = strlen(s);

    if (len + 1 > 64 /*size of string*/) {
        snprintf(line, sizeof(line), "%s: String is too long for variable %s", token.args[0].arg.str, token.name);
        return (Error){.code = INVALID_STR_LEN, .message = line};
    }

    snprintf(line, sizeof(line), "# This is changing the variable %s to value %s\n", token.name, token.args[0].arg.str);
    addCodeLine(line);
    //skip the quotes
    size_t i;
    for (i = 1; i < len-1; i++) {
        snprintf(line, sizeof(line), "\tmovb $\'%c\', %s+%zu(%%rip)\n", token.args[0].arg.str[i], token.name, i-1);
        addCodeLine(line);
    }
    snprintf(line, sizeof(line), "\tmovb $0, %s+%zu(%%rip)\n\n", token.name, i-1);
    addCodeLine(line);

    return OK;
}

static Error buildVarBool(TokenBuild token) {
    char line[256];
    if (token.name == NULL || token.arg_count != 1|| token.args[0].type != ARG_BOOL) {
        snprintf(line, sizeof(line), "%s: Invalid way of making the variable", token.name);
        return (Error){.code = INVALID_VARIABLE_ERROR, .message = line};
    }
    snprintf(line, sizeof(line), "\tmovb $%d, %s(%%rip)\n\n", token.args[0].arg.b ? 1 : 0, token.name);
    addCodeLine(line);
    return OK;
}