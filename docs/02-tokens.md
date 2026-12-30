# 2. Token contract (lexer → parser)

The lexer returns exactly these token names. They are declared with `%token` in the grammar file. The Makefile runs Bison with `-d -o build/y.tab.c`, which generates **`build/y.tab.h`**, so the lexer uses:

```c
#include "y.tab.h"
```

(`build/` is already on the include path.) Every keyword token has a `K_` prefix, because a bare `BEGIN` clashes with Flex's own `BEGIN` macro.

## Keywords (24)

| Lexeme | Token | Lexeme | Token |
| --- | --- | --- | --- |
| `BILL` | `K_BILL` | `TAX` | `K_TAX` |
| `BEGIN` | `K_BEGIN` | `PRINT` | `K_PRINT` |
| `END` | `K_END` | `IF` | `K_IF` |
| `VAR` | `K_VAR` | `ELSE` | `K_ELSE` |
| `ITEM` | `K_ITEM` | `REPEAT` | `K_REPEAT` |
| `PRICE` | `K_PRICE` | `TIMES` | `K_TIMES` |
| `QTY` | `K_QTY` | `WHILE` | `K_WHILE` |
| `SET` | `K_SET` | `SUBTOTAL` | `K_SUBTOTAL` |
| `ADD` | `K_ADD` | `AND` | `K_AND` |
| `DISCOUNT` | `K_DISCOUNT` | `OR` | `K_OR` |
| `INT` | `K_INT` | `NOT` | `K_NOT` |
| `FLOAT` | `K_FLOAT` | `STRING` | `K_STRING` |

## Identifiers and constants

| Token | Regular expression | `yylval` field |
| --- | --- | --- |
| `ID` | `[A-Za-z_][A-Za-z0-9_]*` (max 31 chars) | `sval` (a `strdup`'d name) |
| `INT_LIT` | `[0-9]+` | `ival` (int) |
| `FLOAT_LIT` | `[0-9]+\.[0-9]+` | `fval` (double) |
| `STRING_LIT` | `\"[^\"\n]*\"` | `sval` (without the quotes) |

## Operators and delimiters

| Lexeme | Token | Lexeme | Token |
| --- | --- | --- | --- |
| `+` | `PLUS` | `>=` | `GE` |
| `-` | `MINUS` | `=` | `ASSIGN` |
| `*` | `MUL` | `%` | `PERCENT` |
| `/` | `DIV` | `.` | `DOT` |
| `^` | `POW` | `:` | `COLON` |
| `==` | `EQ` | `;` | `SEMI` |
| `!=` | `NE` | `,` | `COMMA` |
| `<` | `LT` | `(` `)` | `LPAREN` `RPAREN` |
| `>` | `GT` | `{` `}` | `LBRACE` `RBRACE` |
| `<=` | `LE` | | |

Whitespace (`[ \t\r]+`) and comments (`"//".*`) are skipped. Newlines increment `yylineno`; use `%option yylineno` (and `%option nounput noinput` is recommended to avoid unused-function warnings under `-Wall -Wextra`). The Makefile already passes `--noyywrap` to Flex, so `%option noyywrap` is optional.

## Lexical errors and recovery

Every lexical error is reported through `report_error(PHASE_LEXICAL, ...)`, counted, and then **recovered by returning the closest valid token**, so that parsing can continue.

| Code | Pattern | Message | Recovery |
| --- | --- | --- | --- |
| L1 | any other single character, e.g. `@ # $ &` | `Invalid character '@'` | Skip the character; return nothing |
| L2 | `[0-9]+\.[0-9]+(\.[0-9]+)+`, e.g. `6.90.5` | `Malformed number '6.90.5'` | Return `FLOAT_LIT` with `atof(yytext)` |
| L3 | `\"[^\"\n]*` (no closing quote before the newline) | `Unterminated string literal` | Set `yylval.sval` (`strdup` of text so far) and return `STRING_LIT` |
| L4 | `[0-9]+[A-Za-z_][A-Za-z0-9_]*`, e.g. `2for1` | `Invalid identifier '2for1' (cannot start with a digit)` | Set `yylval.sval = strdup(yytext)` and return `ID` |
| L5 | an identifier longer than 31 characters | `Identifier too long (max 31)` | Truncate to 31 chars, set `yylval.sval` (`strdup`), and return `ID` |

### Rule order in the `.l` file

1. Keywords
2. L2 (before `FLOAT_LIT`) and L4 (before `INT_LIT`); longest match handles the rest
3. The identifier rule
4. Operators, with two-character operators before one-character ones
5. The catch-all `.` rule (L1) **last**

## Token table output

With the `-t` flag, the lexer also prints one line per token:

```
Line  Lexeme            Token
3     ITEM              K_ITEM
3     rice              ID
...
```

Screenshots of this output go in the report as evidence.
