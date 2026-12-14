# 5. Shared interfaces and build

Each file has one owner, and the headers below are frozen. Every member can build and test their own file against **stubs** of the others, so all six can work at the same time.

## File layout

```
ShopBillCompiler/
├── docs/                  this specification
├── src/
│   ├── common.h           shared enums + ExprAttr            (frozen)   Member 3
│   ├── errors.h / .c      report_error, counters, summary               Member 3
│   ├── symtab.h / .c      symbol table                                  Member 3
│   ├── lexer.l            Flex lexer                                    Member 1
│   ├── parser.y           Bison grammar + actions                       Member 2
│   ├── semantic.h / .c    semantic checks called from parser.y          Member 4
│   └── main.c             arguments, opens the file, calls yyparse()    Member 5
├── stubs/                 stand-in files, NOT built into the compiler
│   ├── tokens_only.y      %token list + 1-line grammar, for Member 1   (Member 2)
│   └── semantic_stub.c    no-op semantic functions, for Member 2       (Member 4)
├── unit_tests/            standalone tests with their own main(), NOT built
│   └── test_semantic.c                                                  Member 4
├── tests/
│   ├── run.sh             runs every case, diffs against .expected      Member 6
│   └── cases/             <category>-NN-<name>.sb + .expected           Member 6
├── Makefile                                                             Member 5
└── .github/workflows/                                                   Member 5
```

The Makefile builds **every** `.l`, `.y` and `.c` file it finds, except those under `build/`, `stubs/` and `unit_tests/`. Anything with its own `main()` or a duplicate definition must live in one of those two folders.

## `common.h` (frozen)

```c
#ifndef COMMON_H
#define COMMON_H

typedef enum { T_INT, T_FLOAT, T_STRING, T_BOOL, T_ITEM, T_ERROR } DataType;
typedef enum { SYM_VAR, SYM_ITEM } SymKind;
typedef enum { PHASE_LEXICAL, PHASE_SYNTAX, PHASE_SEMANTIC } ErrorPhase;

typedef struct {
    DataType type;
    int      is_const;   /* 1 if built only from literals */
    double   value;      /* valid only when is_const == 1 */
} ExprAttr;

const char *type_name(DataType t);   /* "INT", "FLOAT", ...; defined in src/errors.c */

extern int yylineno;
extern int opt_tokens;               /* 1 when -t is passed; defined in src/errors.c */
#endif
```

## Bison `%union` (in `parser.y`)

```c
%code requires { #include "common.h" }

%union {
    int      ival;
    double   fval;
    char    *sval;
    int      dtype;    /* for the 'type' non-terminal */
    ExprAttr attr;     /* for 'expr' */
}
%token <ival> INT_LIT
%token <fval> FLOAT_LIT
%token <sval> STRING_LIT ID
%type  <attr> expr
%type  <dtype> type
```

`%code requires` puts the `#include` into the generated `y.tab.h`, so the lexer sees `ExprAttr` too.

## `errors.h`

```c
void report_error(ErrorPhase phase, int line, const char *fmt, ...);
int  error_count(ErrorPhase phase);
void print_summary(void);
```

### Output format

Every error is printed to **stdout** in exactly one format:

```
[LEXICAL ERROR] Line 4: Invalid character '@'
[SYNTAX ERROR] Line 4: syntax error, unexpected K_TAX, expecting SEMI
[SEMANTIC ERROR] Line 5: Undeclared identifier 'banana'
```

Every run ends with:

```
----------------------------------------
Lexical errors : 0
Syntax errors  : 1
Semantic errors: 2
Result: COMPILATION FAILED
```

or `Result: COMPILATION SUCCESSFUL` when all three counts are 0. The exit code is 0 on success and 1 if any error occurred.

## `symtab.h`

```c
typedef struct Symbol {
    char *name; SymKind kind; DataType type;
    int decl_line; int initialised;
    struct Symbol *next;
} Symbol;

void    st_init(void);
Symbol *st_lookup(const char *name);                  /* NULL if absent */
Symbol *st_insert(const char *name, SymKind kind,
                  DataType type, int line);           /* NULL if duplicate */
void    st_print(void);
void    st_free(void);
```

## `semantic.h` (the functions `parser.y` actions call)

```c
/* expressions: each returns the result attribute; T_ERROR on failure */
ExprAttr sem_literal_int(int v);
ExprAttr sem_literal_float(double v);
ExprAttr sem_literal_string(void);
ExprAttr sem_subtotal(void);
ExprAttr sem_id_ref(const char *name, int line);                 /* S1, S7 */
ExprAttr sem_field(const char *item, const char *field, int line); /* S1, S6, S16 */
ExprAttr sem_arith(char op, ExprAttr a, ExprAttr b, int line);    /* + - * / ^  S4, S13 */
ExprAttr sem_negate(ExprAttr a, int line);                        /* S4 */
ExprAttr sem_relational(const char *op, ExprAttr a, ExprAttr b, int line); /* S4 */
ExprAttr sem_logical(const char *op, ExprAttr a, ExprAttr b, int line);    /* S5 */
ExprAttr sem_not(ExprAttr a, int line);                           /* S5 */

/* statements */
void sem_declare_var(const char *name, DataType t, ExprAttr *init, int line); /* S2, S3; init NULL if none */
void sem_declare_item(const char *name, ExprAttr price, ExprAttr qty, int line); /* S2, S10, S11, S14 */
void sem_assign(const char *name, ExprAttr v, int line);         /* S1, S3, S8 */
void sem_add(const char *item, ExprAttr qty, int line);          /* S1, S6, S10, S14 */
void sem_amount(const char *stmt, ExprAttr v, int is_percent, int line); /* DISCOUNT/TAX: S11, S12; flat DISCOUNT: S14 */
void sem_condition(ExprAttr c, int line);                        /* S9 */
void sem_repeat_count(ExprAttr c, int line);                     /* S15 */
```

Example action: `expr: expr MUL expr { $$ = sem_arith('*', $1, $3, yylineno); }`

Control-flow checks run in the header rules (`if_head`, `repeat_head`, `while_head`) so `yylineno` points to the header line before `block` is parsed:

```c
if_head:     K_IF LPAREN expr RPAREN { sem_condition($3, yylineno); } ;
repeat_head: K_REPEAT expr K_TIMES   { sem_repeat_count($2, yylineno); } ;
while_head:  K_WHILE LPAREN expr RPAREN { sem_condition($3, yylineno); } ;
```

The per-item discount form of `item_decl` calls `sem_declare_item(...)` first, then `sem_amount("DISCOUNT", $8, 1, yylineno)` for the discount, so `sem_declare_item` keeps its signature.

## Stubs

| Stub | Made by | Used by | Contents |
| --- | --- | --- | --- |
| `stubs/tokens_only.y` | Member 2 | Member 1 | `%code requires { #include "common.h" }`, `%union`, the `%token` lines from [02-tokens.md](02-tokens.md), and a one-line grammar. `bison -d` on it gives the lexer a working `y.tab.h` before the real grammar exists. |
| `stubs/semantic_stub.c` | Member 4 | Member 2 | Every function in `semantic.h`. Expression functions return `{T_INT, 0, 0}`; statement functions do nothing. |

## Build

Everyone uses **flex 2.6+, bison 3.x, gcc and GNU make** (Ubuntu, WSL, or MSYS2 on Windows). Check with `flex --version && bison --version` on day one.

```sh
make            # builds build/shop-bill-compiler (.exe on Windows)
make test       # builds, then runs tests/run.sh on every case
make clean      # deletes build/
```

Running the compiler:

```sh
build/shop-bill-compiler tests/cases/valid-01-basic.sb        # analyse only
build/shop-bill-compiler file.sb -t                            # also print the token table
build/shop-bill-compiler file.sb -s                            # also print the symbol table
```

Building a unit test by hand (example for Member 4):

```sh
gcc -Wall -Isrc unit_tests/test_semantic.c src/semantic.c src/symtab.c src/errors.c -o build/test_semantic -lm
./build/test_semantic
```
