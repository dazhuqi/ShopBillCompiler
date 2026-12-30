# 6. Test plan (20 cases)

There are 20 cases. Together they cover every category the brief requires, and every category the CI checks for.

## File naming and format

Each case is two files in `tests/cases/`:

- `<category>-NN-<name>.sb` is the input program
- `<category>-NN-<name>.expected` is the **exact stdout** the compiler must print, including the summary block

`<category>` is one of the CI's required prefixes: `valid`, `lexical-error`, `syntax-error`, `semantic-error`, `nested-conditional`, `loop`, `complex-arithmetic`, `missing-delimiter`. CI fails if any category has no case, or if there are fewer than 15 cases.

`tests/run.sh` takes the compiler path as its first argument, runs it on every `.sb` file, diffs the output against the `.expected` file, prints PASS or FAIL per case, and exits non-zero if any case fails.

For the syntax cases, Bison's exact wording after `Line N:` (the list of expected tokens) is only known once the real grammar builds. Write those `.expected` files from the first real run, check them by hand against the lines and tokens below, then commit them.

## Summary

| # | File | Covers | Expected errors |
| --- | --- | --- | --- |
| TC01 | `valid-01-basic` | items, tax, print, SUBTOTAL | none |
| TC02 | `complex-arithmetic-01-precedence` | precedence, unary minus, `^`, item fields | none |
| TC03 | `nested-conditional-01-member-discount` | nested IF/ELSE, AND, string comparison | none |
| TC04 | `loop-01-bulk-buy` | REPEAT and WHILE, OR, NOT | none |
| TC05 | `valid-02-comments` | comments, flat discount | none |
| TC06 | `lexical-error-01-invalid-char` | invalid character | L1 |
| TC07 | `lexical-error-02-bad-number` | malformed number | L2 |
| TC08 | `lexical-error-03-bad-tokens` | invalid identifier, overlong identifier, unterminated string | L4, L5, L3, then 1 syntax error (cascade) |
| TC09 | `missing-delimiter-01-semicolon` | missing `;` | 1 syntax |
| TC10 | `missing-delimiter-02-brace` | missing `}` | 1 syntax |
| TC11 | `missing-delimiter-03-paren` | missing `)` | 1 syntax |
| TC12 | `syntax-error-01-multiple` | missing operand, missing `END`, multiple-error recovery | 2 syntax |
| TC13 | `semantic-error-01-names` | undeclared and duplicate identifiers | S2, S1, S1 |
| TC14 | `semantic-error-02-type-mismatch` | invalid assignments | S3 × 3 |
| TC15 | `semantic-error-03-bad-operations` | incompatible operations, item used as a value, non-BOOL logical op | S4, S7, S4, S5 |
| TC16 | `semantic-error-04-item-rules` | item rules and unknown item field | S10, S6, S8, S6, S16 |
| TC17 | `semantic-error-05-value-checks` | constant price, percentage, REPEAT count, condition, ADD quantity | S14, S12, S15, S9, S14 |
| TC18 | `semantic-error-06-division` | constant division by zero (and the variable case it misses) | S13 |
| TC19 | `valid-03-item-discount` | per-item discount, flat discount | none |
| TC20 | `semantic-error-07-discounts` | per-item and flat discount checks | S12, S11, S14, S14 |

The six cases with no errors end with `Result: COMPILATION SUCCESSFUL`. Every other case ends with `Result: COMPILATION FAILED`.

## Valid programs

### TC01 — `valid-01-basic.sb`

```
BILL "Basic Groceries"
BEGIN
    ITEM rice PRICE 25.90 QTY 2;
    ITEM eggs PRICE 0.50 QTY 30;
    TAX 6%;
    PRINT "Subtotal: ", SUBTOTAL;
END
```

### TC02 — `complex-arithmetic-01-precedence.sb`

In the report, show that `2 + 3 * 4 ^ 2` groups as `2 + (3 * (4 ^ 2))`.

```
BILL "Arithmetic"
BEGIN
    VAR base : FLOAT = 12.50;
    VAR n : INT = 4;
    ITEM bread PRICE base * 2 - 1.5 / (n + 1) QTY n ^ 2 - 10;
    VAR check : FLOAT = -(bread.price + 3) * bread.qty / 2;
    PRINT check, 2 + 3 * 4 ^ 2;
END
```

### TC03 — `nested-conditional-01-member-discount.sb`

```
BILL "Member Discount"
BEGIN
    VAR member : STRING = "Gold";
    ITEM tv PRICE 1999.00 QTY 1;
    IF (SUBTOTAL > 1000 AND member == "Gold") {
        DISCOUNT 15%;
    } ELSE {
        IF (SUBTOTAL > 500) {
            DISCOUNT 5%;
        } ELSE {
            DISCOUNT 0%;
        }
    }
    TAX 6%;
END
```

### TC04 — `loop-01-bulk-buy.sb`

```
BILL "Bulk Buy"
BEGIN
    VAR i : INT = 0;
    ITEM water PRICE 1.20 QTY 6;
    REPEAT 3 TIMES {
        ADD water QTY 6;
    }
    WHILE (i < 2 OR NOT (water.qty >= 24)) {
        ADD water QTY 1;
        SET i = i + 1;
    }
    PRINT "Bottles: ", water.qty;
END
```

### TC05 — `valid-02-comments.sb`

```
// Flat discount voucher
BILL "Voucher"
BEGIN
    ITEM shoes PRICE 159.90 QTY 1;   // one pair
    DISCOUNT 20;                     // RM20 off
    TAX 8%;
END
```

### TC19 — `valid-03-item-discount.sb`

```
BILL "Item Discount"
BEGIN
    ITEM shirt PRICE 39.90 QTY 2 DISCOUNT 20%;
    ITEM socks PRICE 5.00 QTY 3;
    DISCOUNT 10;
    PRINT "Shirts: ", shirt.qty;
END
```

## Lexical errors

### TC06 — `lexical-error-01-invalid-char.sb`

```
BILL "Bad Char"
BEGIN
    ITEM pen PRICE 1.50 QTY 3;
    TAX 6% @;
END
```

Expected: `[LEXICAL ERROR] Line 4: Invalid character '@'`. The character is skipped, and parsing finishes with no other errors.

### TC07 — `lexical-error-02-bad-number.sb`

```
BILL "Bad Number"
BEGIN
    ITEM milk PRICE 6.90.5 QTY 2;
END
```

Expected: `[LEXICAL ERROR] Line 3: Malformed number '6.90.5'`. The lexer recovers with the value 6.9, so no other errors follow.

### TC08 — `lexical-error-03-bad-tokens.sb`

```
BILL "Bad Tokens"
BEGIN
    VAR 2for1 : INT = 2;
    VAR very_long_identifier_name_over_31_chars : INT = 1;
    PRINT "Total is , SUBTOTAL;
END
```

Expected:

- `[LEXICAL ERROR] Line 3: Invalid identifier '2for1' (cannot start with a digit)`
- `[LEXICAL ERROR] Line 4: Identifier too long (max 31)`
- `[LEXICAL ERROR] Line 5: Unterminated string literal`
- `[SYNTAX ERROR] Line 6: ... unexpected K_END ...`. This is a cascade: the unterminated string swallowed the `;`. The report discusses it as a known limitation.

## Missing delimiters and syntax errors

### TC09 — `missing-delimiter-01-semicolon.sb`

```
BILL "Missing Semicolon"
BEGIN
    ITEM soap PRICE 4.20 QTY 2
    TAX 6%;
END
```

Expected: `[SYNTAX ERROR] Line 4: ... unexpected K_TAX ...`. The error is detected on the next token's line, and recovery skips to the `;`.

### TC10 — `missing-delimiter-02-brace.sb`

```
BILL "Missing Brace"
BEGIN
    ITEM jam PRICE 8.00 QTY 1;
    IF (SUBTOTAL > 5) {
        DISCOUNT 10%;
END
```

Expected: `[SYNTAX ERROR] Line 6: ... unexpected K_END ...`.

### TC11 — `missing-delimiter-03-paren.sb`

```
BILL "Missing Paren"
BEGIN
    ITEM tea PRICE 3.50 QTY 4;
    VAR cost : FLOAT = (tea.price + 2 * tea.qty;
    PRINT tea.price;
END
```

Expected: `[SYNTAX ERROR] Line 4: ... unexpected SEMI, expecting ... RPAREN`. After recovery, line 5 parses with no errors.

### TC12 — `syntax-error-01-multiple.sb`

No `END`, on purpose.

```
BILL "Missing Operand"
BEGIN
    VAR total : FLOAT = 10.0 * ;
    ITEM cake PRICE 25 QTY 1;
```

Expected: two syntax errors. The first is at line 3 (`unexpected SEMI`). After recovery line 4 parses, and the second is at end of file (`unexpected end of file`). This case shows the parser reports more than one error per run.

## Semantic errors

### TC13 — `semantic-error-01-names.sb`

```
BILL "Names"
BEGIN
    ITEM apple PRICE 2.00 QTY 5;
    VAR apple : INT = 3;
    ADD banana QTY 2;
    PRINT discount_rate;
END
```

Expected:

```
[SEMANTIC ERROR] Line 4: Duplicate declaration of 'apple' (first declared at line 3)
[SEMANTIC ERROR] Line 5: Undeclared identifier 'banana'
[SEMANTIC ERROR] Line 6: Undeclared identifier 'discount_rate'
```

### TC14 — `semantic-error-02-type-mismatch.sb`

```
BILL "Type Mismatch"
BEGIN
    VAR count : INT = 2.5;
    VAR label : STRING = 100;
    VAR rate : FLOAT = 7;
    SET label = "Sale";
    SET count = label;
END
```

Expected:

```
[SEMANTIC ERROR] Line 3: Type mismatch: cannot assign FLOAT to INT variable 'count'
[SEMANTIC ERROR] Line 4: Type mismatch: cannot assign INT to STRING variable 'label'
[SEMANTIC ERROR] Line 7: Type mismatch: cannot assign STRING to INT variable 'count'
```

Line 5 is valid because INT widens to FLOAT, and line 6 is valid too.

### TC15 — `semantic-error-03-bad-operations.sb`

```
BILL "Bad Operations"
BEGIN
    VAR note : STRING = "promo";
    ITEM cola PRICE 2.80 QTY 6;
    VAR x : FLOAT = note * 2;
    VAR y : FLOAT = cola + 1;
    IF (note > 5) {
        DISCOUNT 5%;
    }
    IF (1 AND cola.qty > 0) {
        DISCOUNT 5%;
    }
END
```

Expected:

```
[SEMANTIC ERROR] Line 5: Invalid operands to '*': STRING and INT
[SEMANTIC ERROR] Line 6: Item 'cola' used as a value; use cola.price or cola.qty
[SEMANTIC ERROR] Line 7: Invalid operands to '>': STRING and INT
[SEMANTIC ERROR] Line 10: Invalid operand to 'AND': INT (expected BOOL)
```

The cascade rule applies: the follow-on errors on `x`, `y` and both IF conditions are not reported.

### TC16 — `semantic-error-04-item-rules.sb`

```
BILL "Item Rules"
BEGIN
    VAR budget : FLOAT = 50.0;
    ITEM nuts PRICE 12.90 QTY 1.5;
    ADD budget QTY 2;
    SET nuts = 3;
    VAR p : FLOAT = budget.price;
    VAR w : FLOAT = nuts.weight;
END
```

Expected:

```
[SEMANTIC ERROR] Line 4: Quantity must be INT, found FLOAT
[SEMANTIC ERROR] Line 5: 'budget' is not an item
[SEMANTIC ERROR] Line 6: Cannot assign to item 'nuts'; use ADD to change quantity
[SEMANTIC ERROR] Line 7: 'budget' is not an item
[SEMANTIC ERROR] Line 8: Unknown field 'weight' on item 'nuts'; expected 'price' or 'qty'
```

### TC17 — `semantic-error-05-value-checks.sb`

```
BILL "Value Checks"
BEGIN
    ITEM fan PRICE -89.00 QTY 1;
    DISCOUNT 120%;
    REPEAT 2.5 TIMES {
        ADD fan QTY 1;
    }
    IF (SUBTOTAL) {
        TAX 6%;
    }
    ADD fan QTY 0;
END
```

Expected:

```
[SEMANTIC ERROR] Line 3: PRICE must be positive, found -89
[SEMANTIC ERROR] Line 4: Percentage must be between 0 and 100, found 120
[SEMANTIC ERROR] Line 5: REPEAT count must be INT, found FLOAT
[SEMANTIC ERROR] Line 8: Condition must be BOOL, found FLOAT
[SEMANTIC ERROR] Line 11: QTY must be positive, found 0
```

### TC18 — `semantic-error-06-division.sb`

```
BILL "Division"
BEGIN
    VAR people : INT = 0;
    ITEM pizza PRICE 45.00 QTY 2;
    VAR share : FLOAT = SUBTOTAL / 0;
    VAR each : FLOAT = SUBTOTAL / people;
END
```

Expected: `[SEMANTIC ERROR] Line 5: Division by zero`. Line 6 is **not** flagged, because `people` is only known at runtime. The report states this as a known limitation.

### TC20 — `semantic-error-07-discounts.sb`

```
BILL "Discount Checks"
BEGIN
    ITEM bag PRICE 89.00 QTY 1 DISCOUNT 150%;
    ITEM hat PRICE 25.00 QTY 2 DISCOUNT "half"%;
    DISCOUNT -5;
    DISCOUNT 0;
END
```

Expected:

```
[SEMANTIC ERROR] Line 3: Percentage must be between 0 and 100, found 150
[SEMANTIC ERROR] Line 4: DISCOUNT must be numeric, found STRING
[SEMANTIC ERROR] Line 5: DISCOUNT must be positive, found -5
[SEMANTIC ERROR] Line 6: DISCOUNT must be positive, found 0
```

The per-item discount is checked like a `DISCOUNT ... %` statement. A flat `DISCOUNT` must be positive, so 0 is rejected too.

## In the report

The report's test table has these columns: #, file, purpose, input (or a screenshot of it), expected result, actual result, PASS/FAIL. Actual results come from `make test` output, with a screenshot of each run.
