#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>

bool LIBERROR_COLLECT_ERROR = false;

void err_print_loop(va_list strings) {
    char* s;
    bool inhibit = false;

    while ((s = ((char*) va_arg(strings, char*))) && (s != NULL)) {
        if (strcmp(s, "perror")) {
            fprintf(stderr, "\033[1;39m%s\033[0m", s);
            inhibit = false;
        } else {
            fprintf(stderr, "\033[1;39m");
            perror(NULL);
            fprintf(stderr, "\033[0m");
            
            inhibit = true;
        }
    }

    if (!inhibit)
        fprintf(stderr, "\n");
}

void lcc_ice(char* label, int line, ...) {
    if (label != NULL)
        fprintf(stderr, "\033[1;39m%s:\033[0m", label);
    else
        fprintf(stderr, "\033[1;39m%s:\033[0m", "lcc");

    if (line > 0)
        fprintf(stderr, "\033[1;39m%d:\033[0m ", line);
    else
        fprintf(stderr, " ");

    fprintf(stderr, "\033[1;31minternal compiler error:\033[0m ");

    va_list strings;
    va_start(strings, line);
    err_print_loop(strings);
    va_end(strings);

    fprintf(stderr, "Please file a bug report on the GitHub repository and provide the source code file(s) you used.\n");
    fprintf(stderr, "compilation terminated.\n");

    exit(2);
}

void lcc_fatal(char* label, int line, ...) {
    if (label != NULL)
        fprintf(stderr, "\033[1;39m%s:\033[0m", label);
    else
        fprintf(stderr, "\033[1;39m%s:\033[0m", "lcc");

    if (line > 0)
        fprintf(stderr, "\033[1;39m%d:\033[0m ", line);
    else
        fprintf(stderr, " ");

    fprintf(stderr, "\033[1;31mfatal error:\033[0m ");

    va_list strings;
    va_start(strings, line);
    err_print_loop(strings);
    va_end(strings);

    fprintf(stderr, "compilation terminated.\n");

    exit(1);
}

void lcc_error(char* label, int line, bool* marker, ...) {
    LIBERROR_COLLECT_ERROR = true;

    if (label != NULL)
        fprintf(stderr, "\033[1;39m%s:\033[0m", label);
    else
        fprintf(stderr, "\033[1;39m%s:\033[0m", "lcc");

    if (line > 0)
        fprintf(stderr, "\033[1;39m%d:\033[0m ", line);
    else
        fprintf(stderr, " ");

    fprintf(stderr, "\033[1;31merror:\033[0m ");

    va_list strings;
    va_start(strings, marker);
    err_print_loop(strings);
    va_end(strings);

    if (marker != NULL)
        *marker = true;
}

void lcc_info(char* label, char* str) {
    printf("\033[1;39m%s: \033[1;36minfo: \033[1;39m%s\033[0m\n", label, str);
}
