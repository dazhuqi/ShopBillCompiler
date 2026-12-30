/*
 * semantic.c - semantic checks for ShopBill
 *
 * Every function in semantic.h is defined here. Bison actions in parser.y
 * call them while parsing, so the checks run in one pass.
 *
 *  - Expressions carry an ExprAttr "sticky note": {type, is_const, value}.
 *  - Constant folding: when every operand is a literal, the value is worked
 *    out.
 *  - Cascade rule: an input of type T_ERROR is already reported, so every
 *    check stays silent and passes T_ERROR on. One mistake, one message.
 *
 * Rules and exact messages: docs/04-semantic-rules.md.
 */
#include <math.h>
#include <string.h>

#include "semantic.h"
#include "symtab.h"
#include "errors.h"

/* ================================================================
 * Private helpers (static, not part of the functions)
 * ================================================================ */

/* Build a sticky note from its three parts. */
static ExprAttr make_attr(DataType type, int is_const, double value)
{
    ExprAttr a;
    a.type = type;
    a.is_const = is_const;
    a.value = is_const ? value : 0.0;
    return a;
}

/* The note returned after an error: other checks see it and stay quiet. */
static ExprAttr error_attr(void)
{
    return make_attr(T_ERROR, 0, 0.0);
}

static int is_numeric(DataType t)
{
    return t == T_INT || t == T_FLOAT;
}

/* Assignment / initialisation: same type, or INT widening into FLOAT. */
static int can_assign(DataType target, DataType value)
{
    return target == value || (target == T_FLOAT && value == T_INT);
}

/* Cut off the decimals (toward zero), keeping the result a whole number. */
static double truncate_int(double v)
{
    return (double)(long long)v;
}

/* ================================================================
 * Expressions: leaves (no inputs, so they can never report an error)
 * ================================================================ */

ExprAttr sem_literal_int(int v)
{
    return make_attr(T_INT, 1, (double)v);
}

ExprAttr sem_literal_float(double v)
{
    return make_attr(T_FLOAT, 1, v);
}

/* Strings are never used in maths, so their value is not tracked. */
ExprAttr sem_literal_string(void)
{
    return make_attr(T_STRING, 0, 0.0);
}

/* SUBTOTAL is only known when the bill is computed, which we never do. */
ExprAttr sem_subtotal(void)
{
    return make_attr(T_FLOAT, 0, 0.0);
}

/* ================================================================
 * Expressions: names
 * ================================================================ */

/* A bare name used as a value: S1 if undeclared, S7 if it is an item. */
ExprAttr sem_id_ref(const char *name, int line)
{
    Symbol *s = st_lookup(name);

    if (s == NULL) {
        report_error(PHASE_SEMANTIC, line, "Undeclared identifier '%s'", name);
        return error_attr();
    }
    if (s->kind == SYM_ITEM) {
        report_error(PHASE_SEMANTIC, line,
                     "Item '%s' used as a value; use %s.price or %s.qty",
                     name, name, name);
        return error_attr();
    }
    /* A variable's value is only known at runtime, so it is not constant. */
    return make_attr(s->type, 0, 0.0);
}

/* item.field: checked in the order S1, S6, S16 (docs/04). */
ExprAttr sem_field(const char *item, const char *field, int line)
{
    Symbol *s = st_lookup(item);

    if (s == NULL) {
        report_error(PHASE_SEMANTIC, line, "Undeclared identifier '%s'", item);
        return error_attr();
    }
    if (s->kind != SYM_ITEM) {
        report_error(PHASE_SEMANTIC, line, "'%s' is not an item", item);
        return error_attr();
    }
    if (strcmp(field, "price") == 0) {
        return make_attr(T_FLOAT, 0, 0.0);
    }
    if (strcmp(field, "qty") == 0) {
        return make_attr(T_INT, 0, 0.0);
    }
    report_error(PHASE_SEMANTIC, line,
                 "Unknown field '%s' on item '%s'; expected 'price' or 'qty'",
                 field, item);
    return error_attr();
}

/* ================================================================
 * Expressions: operators
 * ================================================================ */

/* + - * / ^  :  S4 for non-numbers, S13 for division by a constant 0. */
ExprAttr sem_arith(char op, ExprAttr a, ExprAttr b, int line)
{
    DataType result;
    double v;

    if (a.type == T_ERROR || b.type == T_ERROR) {
        return error_attr();                       /* cascade: stay quiet */
    }
    if (!is_numeric(a.type) || !is_numeric(b.type)) {
        report_error(PHASE_SEMANTIC, line, "Invalid operands to '%c': %s and %s",
                     op, type_name(a.type), type_name(b.type));
        return error_attr();
    }

    /* INT with INT stays INT; any FLOAT makes the result FLOAT. */
    result = (a.type == T_INT && b.type == T_INT) ? T_INT : T_FLOAT;

    /* Check the divisor alone, so SUBTOTAL / 0 is caught too. */
    if (op == '/' && b.is_const && b.value == 0.0) {
        report_error(PHASE_SEMANTIC, line, "Division by zero");
        return error_attr();
    }

    /* Constant folding: only when both sides are known. */
    if (!(a.is_const && b.is_const)) {
        return make_attr(result, 0, 0.0);
    }

    switch (op) {
        case '+': v = a.value + b.value; break;
        case '-': v = a.value - b.value; break;
        case '*': v = a.value * b.value; break;
        case '/':
            if (result == T_INT) {
                /* INT / INT truncates toward zero: 7 / 2 = 3 */
                v = (double)((long long)a.value / (long long)b.value);
            } else {
                v = a.value / b.value;
            }
            break;
        case '^': v = pow(a.value, b.value); break;
        default:  return make_attr(result, 0, 0.0);
    }

    /* A result like 0 ^ -1 is infinite: give up folding rather than guess. */
    if (!isfinite(v)) {
        return make_attr(result, 0, 0.0);
    }
    /* INT ^ INT stays INT (type table), so 2 ^ -1 folds to 0, like INT / INT. */
    if (result == T_INT && op == '^' && fabs(v) < 9.0e18) {
        v = truncate_int(v);
    }
    return make_attr(result, 1, v);
}

/* Unary minus: S4 in its one-operand form. -89.00 stays constant. */
ExprAttr sem_negate(ExprAttr a, int line)
{
    if (a.type == T_ERROR) {
        return error_attr();
    }
    if (!is_numeric(a.type)) {
        report_error(PHASE_SEMANTIC, line,
                     "Invalid operand to '-': %s (expected INT or FLOAT)",
                     type_name(a.type));
        return error_attr();
    }
    return make_attr(a.type, a.is_const, -a.value);
}

/* == != accept two numbers or two STRINGs; < > <= >= accept numbers only. */
ExprAttr sem_relational(const char *op, ExprAttr a, ExprAttr b, int line)
{
    int both_numbers, ok;

    if (a.type == T_ERROR || b.type == T_ERROR) {
        return error_attr();
    }

    both_numbers = is_numeric(a.type) && is_numeric(b.type);
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        ok = both_numbers || (a.type == T_STRING && b.type == T_STRING);
    } else {
        ok = both_numbers;
    }

    if (!ok) {
        report_error(PHASE_SEMANTIC, line, "Invalid operands to '%s': %s and %s",
                     op, type_name(a.type), type_name(b.type));
        return error_attr();
    }
    return make_attr(T_BOOL, 0, 0.0);
}

/* AND / OR: check the left operand first, report at most one S5. */
ExprAttr sem_logical(const char *op, ExprAttr a, ExprAttr b, int line)
{
    if (a.type == T_ERROR || b.type == T_ERROR) {
        return error_attr();
    }
    if (a.type != T_BOOL) {
        report_error(PHASE_SEMANTIC, line, "Invalid operand to '%s': %s (expected BOOL)",
                     op, type_name(a.type));
        return error_attr();
    }
    if (b.type != T_BOOL) {
        report_error(PHASE_SEMANTIC, line, "Invalid operand to '%s': %s (expected BOOL)",
                     op, type_name(b.type));
        return error_attr();
    }
    return make_attr(T_BOOL, 0, 0.0);
}

ExprAttr sem_not(ExprAttr a, int line)
{
    if (a.type == T_ERROR) {
        return error_attr();
    }
    if (a.type != T_BOOL) {
        report_error(PHASE_SEMANTIC, line, "Invalid operand to 'NOT': %s (expected BOOL)",
                     type_name(a.type));
        return error_attr();
    }
    return make_attr(T_BOOL, 0, 0.0);
}

/* ================================================================
 * Statements
 * ================================================================ */

/* VAR name : TYPE [= expr] ;   S2, S3 */
void sem_declare_var(const char *name, DataType t, ExprAttr *init, int line)
{
    Symbol *old = st_lookup(name);
    Symbol *s;

    if (old != NULL) {
        /* The first declaration stays; this one is not inserted. */
        report_error(PHASE_SEMANTIC, line,
                     "Duplicate declaration of '%s' (first declared at line %d)",
                     name, old->decl_line);
        return;
    }

    if (init != NULL && init->type != T_ERROR && !can_assign(t, init->type)) {
        report_error(PHASE_SEMANTIC, line,
                     "Type mismatch: cannot assign %s to %s variable '%s'",
                     type_name(init->type), type_name(t), name);
    }

    /* Inserted even after a type error, so later uses do not raise S1. */
    s = st_insert(name, SYM_VAR, t, line);
    if (s != NULL && init != NULL) {
        s->initialised = 1;
    }
}

/* ITEM name PRICE expr QTY expr ;   S2, S11, S14, S10 */
void sem_declare_item(const char *name, ExprAttr price, ExprAttr qty, int line)
{
    Symbol *old = st_lookup(name);
    Symbol *s;

    if (old != NULL) {
        report_error(PHASE_SEMANTIC, line,
                     "Duplicate declaration of '%s' (first declared at line %d)",
                     name, old->decl_line);
        return;
    }

    if (price.type != T_ERROR) {
        if (!is_numeric(price.type)) {
            report_error(PHASE_SEMANTIC, line, "PRICE must be numeric, found %s",
                         type_name(price.type));
        } else if (price.is_const && price.value <= 0.0) {
            report_error(PHASE_SEMANTIC, line, "PRICE must be positive, found %g",
                         price.value);
        }
    }

    if (qty.type != T_ERROR) {
        if (qty.type != T_INT) {
            report_error(PHASE_SEMANTIC, line, "Quantity must be INT, found %s",
                         type_name(qty.type));
        } else if (qty.is_const && qty.value <= 0.0) {
            report_error(PHASE_SEMANTIC, line, "QTY must be positive, found %g",
                         qty.value);
        }
    }

    /* Inserted even with errors, so later uses of the name still work. */
    s = st_insert(name, SYM_ITEM, T_ITEM, line);
    if (s != NULL) {
        s->initialised = 1;
    }
}

/* SET name = expr ;   S1, S8, S3 */
void sem_assign(const char *name, ExprAttr v, int line)
{
    Symbol *s = st_lookup(name);

    if (s == NULL) {
        report_error(PHASE_SEMANTIC, line, "Undeclared identifier '%s'", name);
        return;
    }
    if (s->kind == SYM_ITEM) {
        report_error(PHASE_SEMANTIC, line,
                     "Cannot assign to item '%s'; use ADD to change quantity", name);
        return;
    }
    if (v.type == T_ERROR) {
        return;
    }
    if (!can_assign(s->type, v.type)) {
        report_error(PHASE_SEMANTIC, line,
                     "Type mismatch: cannot assign %s to %s variable '%s'",
                     type_name(v.type), type_name(s->type), name);
        return;
    }
    s->initialised = 1;
}

/* ADD item QTY expr ;   checked in the order S1, S6, S10, S14 */
void sem_add(const char *item, ExprAttr qty, int line)
{
    Symbol *s = st_lookup(item);

    if (s == NULL) {
        report_error(PHASE_SEMANTIC, line, "Undeclared identifier '%s'", item);
        return;                                  /* S1 only, no S6 as well */
    }
    if (s->kind != SYM_ITEM) {
        report_error(PHASE_SEMANTIC, line, "'%s' is not an item", item);
        return;
    }
    if (qty.type == T_ERROR) {
        return;
    }
    if (qty.type != T_INT) {
        report_error(PHASE_SEMANTIC, line, "Quantity must be INT, found %s",
                     type_name(qty.type));
        return;
    }
    if (qty.is_const && qty.value <= 0.0) {
        report_error(PHASE_SEMANTIC, line, "QTY must be positive, found %g", qty.value);
    }
}

/* DISCOUNT / TAX amounts (also the per-item DISCOUNT):
 * S11 if not a number; then S12 for a percentage outside 0-100,
 * or S14 for a flat amount that is not positive. Value checks need a constant. */
void sem_amount(const char *stmt, ExprAttr v, int is_percent, int line)
{
    if (v.type == T_ERROR) {
        return;
    }
    if (!is_numeric(v.type)) {
        report_error(PHASE_SEMANTIC, line, "%s must be numeric, found %s",
                     stmt, type_name(v.type));
        return;
    }
    if (!v.is_const) {
        return;
    }
    if (is_percent) {
        if (v.value < 0.0 || v.value > 100.0) {
            report_error(PHASE_SEMANTIC, line,
                         "Percentage must be between 0 and 100, found %g", v.value);
        }
    } else if (v.value <= 0.0) {
        report_error(PHASE_SEMANTIC, line, "%s must be positive, found %g",
                     stmt, v.value);
    }
}

/* IF ( cond ) / WHILE ( cond ):   S9 */
void sem_condition(ExprAttr c, int line)
{
    if (c.type == T_ERROR) {
        return;
    }
    if (c.type != T_BOOL) {
        report_error(PHASE_SEMANTIC, line, "Condition must be BOOL, found %s",
                     type_name(c.type));
    }
}

/* REPEAT count TIMES:   S15 */
void sem_repeat_count(ExprAttr c, int line)
{
    if (c.type == T_ERROR) {
        return;
    }
    if (c.type != T_INT) {
        report_error(PHASE_SEMANTIC, line, "REPEAT count must be INT, found %s",
                     type_name(c.type));
    }
}
