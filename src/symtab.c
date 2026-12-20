#include "symtab.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SYMTAB_BUCKETS 211

static Symbol *buckets[SYMTAB_BUCKETS];

static unsigned int hash_name(const char *name) {
    unsigned long h = 5381;
    unsigned char c;

    while ((c = (unsigned char)*name++) != '\0') {
        h = ((h << 5) + h) + c; /* djb2: h * 33 + c */
    }
    return (unsigned int)(h % SYMTAB_BUCKETS);
}

static char *dup_string(const char *s) {
    size_t len = strlen(s) + 1;
    char *copy = (char *)malloc(len);
    if (copy != NULL) {
        memcpy(copy, s, len);
    }
    return copy;
}

static const char *kind_name(SymKind kind) {
    switch (kind) {
        case SYM_VAR:  return "VAR";
        case SYM_ITEM: return "ITEM";
        default:       return "UNKNOWN";
    }
}

void st_init(void) {
    st_free();
}

Symbol *st_lookup(const char *name) {
    unsigned int idx;
    Symbol *cur;

    if (name == NULL) {
        return NULL;
    }

    idx = hash_name(name);
    for (cur = buckets[idx]; cur != NULL; cur = cur->next) {
        if (strcmp(cur->name, name) == 0) {
            return cur;
        }
    }
    return NULL;
}

Symbol *st_insert(const char *name, SymKind kind, DataType type, int line) {
    unsigned int idx;
    Symbol *node;

    if (name == NULL) {
        return NULL;
    }
    if (st_lookup(name) != NULL) {
        return NULL; /* duplicate: keep the first declaration */
    }

    node = (Symbol *)malloc(sizeof(Symbol));
    if (node == NULL) {
        return NULL;
    }

    node->name = dup_string(name);
    if (node->name == NULL) {
        free(node);
        return NULL;
    }

    node->kind        = kind;
    node->type        = type;
    node->decl_line   = line;
    node->initialised = 0;

    idx = hash_name(name);
    node->next   = buckets[idx];
    buckets[idx] = node;
    return node;
}

void st_print(void) {
    size_t count = 0;
    size_t i, j;
    Symbol *cur;
    Symbol **list = NULL;

    for (i = 0; i < SYMTAB_BUCKETS; i++) {
        for (cur = buckets[i]; cur != NULL; cur = cur->next) {
            count++;
        }
    }

    printf("\n=== SYMBOL TABLE ===\n");
    printf("%-20s %-8s %-8s %-10s %-11s\n",
           "Name", "Kind", "Type", "Decl Line", "Initialised");
    printf("-------------------------------------------------------------\n");

    if (count == 0) {
        printf("(empty)\n\n");
        return;
    }

    list = (Symbol **)malloc(count * sizeof(Symbol *));
    if (list == NULL) {
        /* Fallback: print in bucket order if allocation fails */
        for (i = 0; i < SYMTAB_BUCKETS; i++) {
            for (cur = buckets[i]; cur != NULL; cur = cur->next) {
                printf("%-20s %-8s %-8s %-10d %-11d\n",
                       cur->name, kind_name(cur->kind),
                       type_name(cur->type), cur->decl_line, cur->initialised);
            }
        }
        printf("\n");
        return;
    }

    j = 0;
    for (i = 0; i < SYMTAB_BUCKETS; i++) {
        for (cur = buckets[i]; cur != NULL; cur = cur->next) {
            list[j++] = cur;
        }
    }

    /* Insertion sort by decl_line (tie-break by name) for readable output */
    for (i = 1; i < count; i++) {
        Symbol *key = list[i];
        size_t pos = i;
        while (pos > 0 &&
               (list[pos - 1]->decl_line > key->decl_line ||
                (list[pos - 1]->decl_line == key->decl_line &&
                 strcmp(list[pos - 1]->name, key->name) > 0))) {
            list[pos] = list[pos - 1];
            pos--;
        }
        list[pos] = key;
    }

    for (i = 0; i < count; i++) {
        printf("%-20s %-8s %-8s %-10d %-11d\n",
               list[i]->name, kind_name(list[i]->kind),
               type_name(list[i]->type), list[i]->decl_line,
               list[i]->initialised);
    }

    printf("\n");
    free(list);
}

void st_free(void) {
    size_t i;

    for (i = 0; i < SYMTAB_BUCKETS; i++) {
        Symbol *cur = buckets[i];
        while (cur != NULL) {
            Symbol *next = cur->next;
            free(cur->name);
            free(cur);
            cur = next;
        }
        buckets[i] = NULL;
    }
}