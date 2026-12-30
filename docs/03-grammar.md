# 3. Context-free grammar

The grammar has 21 non-terminals, and `program` is the start symbol. It must build with **0 shift/reduce and 0 reduce/reduce conflicts**. This grammar has been checked with Bison and has no conflicts; keep it that way.

There is no dangling-else ambiguity, because blocks always need braces. An inner `IF` closes with its own `}`, so an `ELSE` can only belong to one `IF`. The control-flow headers (`if_head`, `repeat_head`, `while_head`) and `opt_else` are factored out so condition/count semantic checks run immediately after the header with the header's `yylineno` (before parsing `block`) without introducing mid-rule conflicts.

```
program       → K_BILL STRING_LIT K_BEGIN stmt_list K_END

stmt_list     → stmt_list stmt
              | ε

stmt          → var_decl | item_decl | assign_stmt | add_stmt
              | discount_stmt | tax_stmt | print_stmt
              | if_stmt | repeat_stmt | while_stmt
              | error SEMI                      /* syntax error recovery */

var_decl      → K_VAR ID COLON type SEMI
              | K_VAR ID COLON type ASSIGN expr SEMI

type          → K_INT | K_FLOAT | K_STRING

item_decl     → K_ITEM ID K_PRICE expr K_QTY expr SEMI
              | K_ITEM ID K_PRICE expr K_QTY expr K_DISCOUNT expr PERCENT SEMI  /* per-item discount */
assign_stmt   → K_SET ID ASSIGN expr SEMI
add_stmt      → K_ADD ID K_QTY expr SEMI

discount_stmt → K_DISCOUNT expr PERCENT SEMI      /* percentage */
              | K_DISCOUNT expr SEMI              /* flat amount */
tax_stmt      → K_TAX expr PERCENT SEMI

print_stmt    → K_PRINT print_list SEMI
print_list    → print_list COMMA expr
              | expr

if_stmt       → if_head block opt_else
if_head       → K_IF LPAREN expr RPAREN
opt_else      → K_ELSE block
              | ε
repeat_stmt   → repeat_head block
repeat_head   → K_REPEAT expr K_TIMES
while_stmt    → while_head block
while_head    → K_WHILE LPAREN expr RPAREN
block         → LBRACE stmt_list RBRACE

expr          → expr K_OR expr   | expr K_AND expr  | K_NOT expr
              | expr EQ expr     | expr NE expr
              | expr LT expr     | expr GT expr
              | expr LE expr     | expr GE expr
              | expr PLUS expr   | expr MINUS expr
              | expr MUL expr    | expr DIV expr
              | expr POW expr
              | MINUS expr       %prec UMINUS
              | LPAREN expr RPAREN
              | INT_LIT | FLOAT_LIT | STRING_LIT | ID
              | ID DOT ID                       /* field checked as "price" or "qty" in semantic analysis */
              | K_SUBTOTAL
```

## Precedence and associativity

From lowest to highest, which is the order the declarations appear in the grammar file:

| Level | Operators | Bison declaration | Associativity |
| --- | --- | --- | --- |
| 1 (lowest) | `OR` | `%left K_OR` | left |
| 2 | `AND` | `%left K_AND` | left |
| 3 | `NOT` | `%precedence K_NOT` | unary |
| 4 | `== != < > <= >=` | `%nonassoc EQ NE LT GT LE GE` | none, so `a < b < c` is a syntax error |
| 5 | `+ -` | `%left PLUS MINUS` | left |
| 6 | `* /` | `%left MUL DIV` | left |
| 7 | unary `-` | `%precedence UMINUS` | unary |
| 8 (highest) | `^` | `%right POW` | right, so `2^3^2` = `2^(3^2)` |

`NOT` and `UMINUS` use `%precedence` rather than `%right`: they only need a level, not an associativity, and the Makefile builds with `bison -Wall`, which warns about the unused associativity otherwise.

Worked examples for the report:

- `2 + 3 * 4 ^ 2` parses as `2 + (3 * (4 ^ 2))`
- `-2 ^ 2` parses as `-(2 ^ 2)`
- `NOT a > b` parses as `NOT (a > b)`

## Syntax error handling

- Use `%define parse.error verbose`, so Bison names the unexpected token and the expected ones.
- `yyerror()` reports through `report_error(PHASE_SYNTAX, yylineno, "%s", msg)`.
- `stmt → error SEMI` is panic-mode recovery. It discards tokens up to the next `;`, its action calls `yyerrok`, and parsing continues, so several syntax errors can be reported in one run.
- A syntax error is reported on the line of the token where it was **detected**. For a missing `;` that is the next line. This is expected, and the report should explain it.
- A statement thrown away by error recovery never runs its semantic action, so a name it would have declared stays undeclared.
