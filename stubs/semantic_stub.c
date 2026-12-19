/*
 * semantic_stub.c - STUB semantic checks for testing the parser (Member 2).
 *
 * Lets parser.y link before the real src/semantic.c exists. Nothing is
 * checked here, so no semantic error is ever reported.
 * The (void)x lines only silence "unused parameter" warnings.
 */

#include "semantic.h"

/* Every expression is "an INT whose value is unknown". */
static ExprAttr dummy(void) {
    ExprAttr r = {T_INT, 0, 0};
    return r;
}

/* Expressions */
ExprAttr sem_literal_int(int v)      { (void)v; return dummy(); }
ExprAttr sem_literal_float(double v) { (void)v; return dummy(); }
ExprAttr sem_literal_string(void)    { return dummy(); }
ExprAttr sem_subtotal(void)          { return dummy(); }

ExprAttr sem_id_ref(const char *name, int line) {
    (void)name; (void)line;
    return dummy();
}

ExprAttr sem_field(const char *item, const char *field, int line) {
    (void)item; (void)field; (void)line;
    return dummy();
}

ExprAttr sem_arith(char op, ExprAttr a, ExprAttr b, int line) {
    (void)op; (void)a; (void)b; (void)line;
    return dummy();
}

ExprAttr sem_negate(ExprAttr a, int line) {
    (void)a; (void)line;
    return dummy();
}

ExprAttr sem_relational(const char *op, ExprAttr a, ExprAttr b, int line) {
    (void)op; (void)a; (void)b; (void)line;
    return dummy();
}

ExprAttr sem_logical(const char *op, ExprAttr a, ExprAttr b, int line) {
    (void)op; (void)a; (void)b; (void)line;
    return dummy();
}

ExprAttr sem_not(ExprAttr a, int line) {
    (void)a; (void)line;
    return dummy();
}

/* Statements */
void sem_declare_var(const char *name, DataType t, ExprAttr *init, int line) {
    (void)name; (void)t; (void)init; (void)line;
}

void sem_declare_item(const char *name, ExprAttr price, ExprAttr qty, int line) {
    (void)name; (void)price; (void)qty; (void)line;
}

void sem_assign(const char *name, ExprAttr v, int line) {
    (void)name; (void)v; (void)line;
}

void sem_add(const char *item, ExprAttr qty, int line) {
    (void)item; (void)qty; (void)line;
}

void sem_amount(const char *stmt, ExprAttr v, int is_percent, int line) {
    (void)stmt; (void)v; (void)is_percent; (void)line;
}

void sem_condition(ExprAttr c, int line) {
    (void)c; (void)line;
}

void sem_repeat_count(ExprAttr c, int line) {
    (void)c; (void)line;
}
