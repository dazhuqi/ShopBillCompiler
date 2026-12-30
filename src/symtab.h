#ifndef SYMTAB_H
#define SYMTAB_H

#include "common.h"

typedef struct Symbol {
    char *name;
    SymKind kind;
    DataType type;
    int decl_line;
    int initialised;
    struct Symbol *next;
} Symbol;

void st_init(void);
Symbol *st_lookup(const char *name);
Symbol *st_insert(const char *name, SymKind kind, DataType type, int line);
void st_print(void);
void st_free(void);

#endif