#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include <dirent.h>
#include <locale.h>
#include <wchar.h>

#include "converter.h"
#include "parser.h"
#include "errors.h"
#include "tokenizer.h"

int main(void) {
    if (!setlocale(LC_ALL, "C.UTF-8") &&
    !setlocale(LC_ALL, "en_US.UTF-8") &&
    !setlocale(LC_ALL, "ja_JP.UTF-8")) {
        fprintf(stderr, "no UTF-8 locale available\n");
    }

    const char *extension1 = "kgr";
    const char *extension2 = "篝";

    //Get the path for the files
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        return EXIT_FAILURE;
    }

    DIR *dir = opendir("../kagarigo-files");
    if (dir == NULL) {
        perror("opendir");
        return EXIT_FAILURE;
    }

    //In the directory, find any file with the extension
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        const char *dot = strrchr(entry->d_name, '.');
        if (dot != NULL && dot != entry->d_name &&
            (strcmp(dot + 1, extension1) == 0 || strcmp(dot + 1, extension2) == 0)) {
            char path[PATH_MAX];
            int n = snprintf(path, sizeof(path), "../kagarigo-files/%s", entry->d_name);
            if (n < 0 || (size_t)n >= sizeof(path)) {
                fprintf(stderr, "path too long: %s\n", entry->d_name);
                continue;
            }

            FILE *fptr = fopen(path, "r");
            if (fptr == NULL) {
                perror(path);
                continue;
            }

            //Parse the file, if any error occurs, it returns here and prints
            Error err = parse(fptr);
            if (err.code != NO_ERROR) {
                free_Tokens();
                fprintf(stderr, "\nan error has occurred in file %s, line %d | %s | Error: %d\n",
                        entry->d_name, err.lineNumber+1, err.message, err.code); // +1 for off by 1 since it starts at 0 and file is at 1
            }

            //safe to put the assembly in file
            buildFile(entry->d_name);
            fclose(fptr);
            free_Tokens();
        }
    }
    closedir(dir);
    return EXIT_SUCCESS;
}
