/*
 * main.c - ShopBill compiler driver
 *
 * Usage: shop-bill-compiler <file.sb> [-t] [-s]
 *   -t  also print the token table (rows are printed by the lexer)
 *   -s  also print the symbol table at the end of the run
 *
 * Runs lexical, syntax and semantic analysis on one .sb file, prints every
 * error and the summary block to stdout, and exits with 0 on success or 1 if
 * any error occurred (docs/05-interfaces.md).
 */

#include <stdio.h>
#include <string.h>

#include "common.h"
#include "errors.h"
#include "symtab.h"

/* Provided by the Flex lexer and the Bison parser. Declared here instead of
 * including y.tab.h so main.c also compiles before the parser exists. */
extern FILE *yyin;
int yyparse(void);

static void print_usage(const char *prog) {
    fprintf(stderr, "Usage: %s <file.sb> [-t] [-s]\n", prog);
    fprintf(stderr, "  -t  also print the token table\n");
    fprintf(stderr, "  -s  also print the symbol table\n");
}

int main(int argc, char *argv[]) {
    const char *path = NULL;
    int show_symtab = 0;
    int i;

    /* Options may come before or after the file name. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-t") == 0) {
            opt_tokens = 1;
        } else if (strcmp(argv[i], "-s") == 0) {
            show_symtab = 1;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option '%s'\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        } else if (path == NULL) {
            path = argv[i];
        } else {
            fprintf(stderr, "Only one input file is allowed\n");
            print_usage(argv[0]);
            return 1;
        }
    }

    if (path == NULL) {
        print_usage(argv[0]);
        return 1;
    }

    yyin = fopen(path, "r");
    if (yyin == NULL) {
        fprintf(stderr, "Cannot open file '%s'\n", path);
        return 1;
    }

    st_init();

    /* Column titles only: the lexer prints one row per token during yyparse(). */
    if (opt_tokens) {
        printf("%-5s %-17s %s\n", "Line", "Lexeme", "Token");
    }

    yyparse();
    fclose(yyin);

    if (show_symtab) {
        st_print();
    }

    print_summary();
    st_free();

    if (error_count(PHASE_LEXICAL) + error_count(PHASE_SYNTAX) +
            error_count(PHASE_SEMANTIC) > 0) {
        return 1;
    }
    return 0;
}