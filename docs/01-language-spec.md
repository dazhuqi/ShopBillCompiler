# 1. Source language: ShopBill

ShopBill is a declarative script that reads like a receipt. Every statement starts with a keyword and ends with `;`. Source files use the **`.sb`** extension.

The compiler **analyses only**: it runs lexical, syntax and semantic analysis and reports errors. It does not compute the bill or generate code.

## Sample program

```
// Weekly grocery bill
BILL "Weekly Groceries"
BEGIN
    VAR member : STRING = "Gold";
    VAR visits : INT = 0;

    ITEM rice  PRICE 25.90 QTY 2;
    ITEM eggs  PRICE 0.50  QTY 30;
    ITEM milk  PRICE 6.90  QTY (1 + 1) * 2;

    REPEAT 2 TIMES {
        ADD eggs QTY 6;
    }

    IF (SUBTOTAL > 100 AND member == "Gold") {
        DISCOUNT 10%;
    } ELSE {
        IF (SUBTOTAL > 50) {
            DISCOUNT 5;
        }
    }

    WHILE (visits < 3) {
        SET visits = visits + 1;
    }

    TAX 6%;
    PRINT "Subtotal: ", SUBTOTAL, " Eggs: ", eggs.qty;
END
```

## Program structure

A program is:

```
BILL "<name>" BEGIN <statements> END
```

Comments start with `//` and run to the end of the line. Whitespace is ignored.

## Supported constructs

| Construct | Syntax | Meaning |
| --- | --- | --- |
| Variable declaration | `VAR name : TYPE ;` or `VAR name : TYPE = expr ;` | Declares a variable, optionally initialised |
| Item declaration | `ITEM name PRICE expr QTY expr ;` or `ITEM name PRICE expr QTY expr DISCOUNT expr % ;` | Declares a purchased item with a unit price and a quantity, optionally with a percentage discount on that item only |
| Assignment | `SET name = expr ;` | Assigns to a declared variable (not to an item) |
| Add quantity | `ADD item QTY expr ;` | Adds to an existing item's quantity |
| Discount | `DISCOUNT expr % ;` or `DISCOUNT expr ;` | Percentage discount on the bill, or a flat amount off (must be positive) |
| Tax | `TAX expr % ;` | Percentage tax on the bill |
| Print | `PRINT expr, expr, ... ;` | Prints a list of values (checked, not run) |
| If / else | `IF ( cond ) { ... }` with optional `ELSE { ... }` | Conditional; braces are mandatory, nesting is allowed |
| Repeat loop | `REPEAT expr TIMES { ... }` | Fixed-count loop |
| While loop | `WHILE ( cond ) { ... }` | Conditional loop |

## Data types

| Type | Literals | Notes |
| --- | --- | --- |
| `INT` | `3`, `120` | Quantities and counts |
| `FLOAT` | `2.50`, `0.5` | Prices and money |
| `STRING` | `"Gold"` | Labels and messages |
| `BOOL` | none | Internal only: the result of comparisons and `AND` / `OR` / `NOT`. It cannot be declared. |
| `ITEM` | none | The kind created by `ITEM`. Fields: `name.price` (FLOAT) and `name.qty` (INT). |

## Expressions

- **Arithmetic:** `+ - * / ^` and unary `-`. `INT / INT` truncates and stays INT, so `7 / 2` is `3`.
- **Relational:** `== != < > <= >=`
- **Logical:** `AND OR NOT`
- **Operands:** parentheses, literals, variables, item fields (`rice.price`, `rice.qty`), and the built-in read-only value `SUBTOTAL` (FLOAT, the sum of price × qty)

## Assumptions and limitations

- Keywords are UPPERCASE and case-sensitive, so `item` is an identifier, not a keyword.
- Identifiers are a letter or `_` followed by letters, digits or `_`, at most 31 characters. Variables and items share one namespace.
- There is a single global scope. A declaration inside a block is still global.
- Currency is implicit (RM). There are no units, dates, arrays, functions, or `ELSE IF` keyword (nest an `IF` inside `ELSE` instead).
- Because nothing is executed, value checks (division by zero, prices, quantities and flat discounts that are not positive, percentages out of range) apply only to **constant** expressions.
