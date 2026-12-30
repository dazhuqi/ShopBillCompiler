# ShopBillCompiler

A mini-compiler front end for **ShopBill**, a small domain-specific language for describing shopping bills, implemented with Flex, Bison, and C. It performs lexical, syntax, and semantic analysis on `.sb` source files and reports errors with line numbers and phase summaries (analysis only; it does not execute or calculate the bill).

## Prerequisites

- Flex 2.6+
- Bison 3.6+ (tested with Bison 3.8 on Ubuntu and MSYS2 UCRT64)
- GCC and GNU Make
- Bash and `diff` (for running the test suite)

## Build

```sh
make
```

This generates `build/shop-bill-compiler` on Linux/macOS or `build/shop-bill-compiler.exe` on Windows (MSYS2). To remove build outputs:

```sh
make clean
```

## Usage

```sh
./build/shop-bill-compiler <file.sb> [-t] [-s]
```

*(On Windows/MSYS2, use `./build/shop-bill-compiler.exe`.)*

- `-t` — print the token table (`Line`, `Lexeme`, `Token`) during lexical analysis
- `-s` — print the symbol table sorted by declaration line after analysis
- Exit code: `0` on `COMPILATION SUCCESSFUL`, `1` if any lexical, syntax, or semantic error is found

Example:

```sh
./build/shop-bill-compiler tests/cases/valid-01-basic.sb -t -s
```

## Testing

Run all 20 integration test cases (covering valid programs, complex arithmetic, nested conditionals, loops, missing delimiters, and lexical, syntax, and semantic errors):

```sh
make test
```

Run the standalone semantic unit tests:

```sh
gcc -Wall -Isrc unit_tests/test_semantic.c src/semantic.c src/symtab.c src/errors.c -o build/test_semantic -lm
./build/test_semantic
```

## Project Layout

```text
ShopBillCompiler/
├── src/
│   ├── lexer.l          Flex lexical analyser
│   ├── parser.y         Bison grammar and syntax analyser
│   ├── semantic.h/.c    Semantic checks (S1–S16) and constant folding
│   ├── symtab.h/.c      Global symbol table (211-bucket hash table)
│   ├── errors.h/.c      Error reporting, counters, and summary
│   ├── common.h         Shared enums and ExprAttr
│   └── main.c           Command-line driver
├── tests/
│   ├── run.sh           Automated test runner
│   └── cases/           20 paired .sb inputs and .expected outputs
├── unit_tests/          Standalone unit tests for semantic checks
├── docs/                Language spec, tokens, grammar, semantic rules, and test plan
└── Makefile             Build and test targets
```
