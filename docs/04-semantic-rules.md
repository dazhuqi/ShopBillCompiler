# 4. Semantic rules

Semantic checks run inside the parser actions, in one pass. Each `expr` carries an attribute `{type, is_const, value}` (`ExprAttr`, see [05-interfaces.md](05-interfaces.md)), so types and constant values flow up the parse tree.

## Symbol table

One global table: a hash table with chaining, 211 buckets. Each entry stores:

| Field | Example |
| --- | --- |
| `name` | `rice` |
| `kind` | `SYM_VAR` or `SYM_ITEM` |
| `type` | `T_INT`, `T_FLOAT`, `T_STRING` (items have type `T_ITEM`) |
| `decl_line` | 7 |
| `initialised` | 1 or 0 |

The `-s` flag prints the table at the end of the run, as evidence for the report.

## Type rules

| Operation | Allowed operands | Result |
| --- | --- | --- |
| `+ - * / ^` | INT with INT | INT (`/` truncates) |
| `+ - * / ^` | any mix of INT and FLOAT | FLOAT |
| unary `-` | INT or FLOAT | the same type |
| `== !=` | two numbers, or two STRINGs | BOOL |
| `< > <= >=` | two numbers only | BOOL |
| `AND OR` | BOOL with BOOL | BOOL |
| `NOT` | BOOL | BOOL |
| `x.price` / `x.qty` | `x` must be an ITEM | FLOAT / INT |
| `SUBTOTAL` | none | FLOAT |

**Assignment and initialisation:** a target accepts the same type. A FLOAT target also accepts an INT (widening). Anything else is an error, including FLOAT into INT.

## Constant folding

If every operand of an expression is a constant, the result is computed and marked constant (`is_const = 1`). For `INT / INT`, constant folding must truncate toward zero (e.g. `(double)((long long)a.value / (long long)b.value)`) so `ExprAttr.value` stays an integer. This is how `-89.00` and `120%` are caught, while values held in variables are not.

For division by zero (**S13**), check the divisor alone (`b.is_const && b.value == 0`) regardless of whether the left operand is constant, so expressions like `SUBTOTAL / 0` are still caught.

## Cascade rule

An expression that already contains an error gets type `T_ERROR`. Any check that receives `T_ERROR` stays **silent**, so a single mistake produces a single message. This rule is part of the contract: the expected test results depend on it.

A declaration that has a type error is **still inserted** into the symbol table, so later uses of that name do not also raise S1.

An undeclared name gives S1 only. The reference becomes `T_ERROR`, so `ADD banana QTY 1;` with no `banana` reports S1 and not S6 as well.

On a duplicate declaration (S2), the **first** entry stays in the table and the second is not inserted. Later uses of the name refer to the first declaration, which is the one the S2 message points to.

## Semantic error catalogue (exact messages)

Every member uses these exact strings so that the expected test outputs match. Numbers inside messages are printed with `%g`.

| Code | Trigger | Message |
| --- | --- | --- |
| S1 | use of a name that was never declared | `Undeclared identifier 'banana'` |
| S2 | the same name declared twice (variables and items included) | `Duplicate declaration of 'apple' (first declared at line 3)` |
| S3 | assigning or initialising with an incompatible type | `Type mismatch: cannot assign FLOAT to INT variable 'count'` |
| S4 | arithmetic or relational operator, or unary `-`, on invalid operand types | `Invalid operands to '*': STRING and INT` |
| S5 | logical operator on a non-BOOL | `Invalid operand to 'AND': INT (expected BOOL)` |
| S6 | `ADD` or a field access on a non-item | `'budget' is not an item` |
| S7 | an item name used directly as a value | `Item 'cola' used as a value; use cola.price or cola.qty` |
| S8 | `SET` on an item | `Cannot assign to item 'nuts'; use ADD to change quantity` |
| S9 | an `IF` / `WHILE` condition that is not BOOL | `Condition must be BOOL, found FLOAT` |
| S10 | an item `QTY` or `ADD ... QTY` that is not INT | `Quantity must be INT, found FLOAT` |
| S11 | a `PRICE`, `DISCOUNT` or `TAX` value that is not numeric | `PRICE must be numeric, found STRING` |
| S12 | a constant `%` value (`DISCOUNT ... %`, `TAX ... %`, or a per-item discount) outside 0–100; 0 and 100 are allowed | `Percentage must be between 0 and 100, found 120` |
| S13 | division by a constant zero | `Division by zero` |
| S14 | a constant price, quantity (in `ITEM` or `ADD`) or flat `DISCOUNT` amount that is ≤ 0 | `PRICE must be positive, found -89` |
| S15 | a `REPEAT` count that is not INT | `REPEAT count must be INT, found FLOAT` |
| S16 | accessing a field other than `price` or `qty` on an item | `Unknown field 'weight' on item 'nuts'; expected 'price' or 'qty'` |

The first word of S11 and S14 is the clause being checked. For S11 it is `PRICE`, `DISCOUNT` or `TAX`; a non-INT `QTY` is S10. For S14 it is `PRICE`, `QTY` or `DISCOUNT`.

For unary minus, S4 has one operand and uses this form: `Invalid operand to '-': STRING (expected INT or FLOAT)`.

For binary `AND` / `OR`, check the left operand first; if it is not BOOL (and not `T_ERROR`), report S5 and return `T_ERROR`; otherwise check the right operand.

For item field access (`ID DOT ID`), check that the name is declared (S1), then that it is an item (S6), then that the field is `"price"` or `"qty"` (S16).

## Known limitations

The compiler does **not** detect:

- division by a variable whose value is zero
- a variable used before it is assigned

Both need runtime values, so they are listed as future enhancements in the report.
