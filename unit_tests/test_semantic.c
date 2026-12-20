/*
 * unit_tests/test_semantic.c 
 *
 * Standalone tests for src/semantic.c. It calls the functions in semantic.h
 * directly, with no lexer or parser: this program plays the parser's role.
 *
 * For each test it prints the EXPECTED message (copied from
 * docs/04-semantic-rules.md), then the ACTUAL output, then PASS or FAIL.
 * PASS checks the number of new errors and the returned type/value.
 * The message text itself also be compared by eye: expected vs actual.
 *
 * Build and run (from the project folder, in the build terminal):
 *   mkdir -p build
 *   gcc -Wall -Wextra -Isrc unit_tests/test_semantic.c src/semantic.c \
 *       src/symtab.c src/errors.c -o build/test_semantic -lm
 *   ./build/test_semantic
 *
 * Exit code: 0 if every test passes, 1 otherwise.
 */
#include <math.h>
#include <stdio.h>

#include "semantic.h"
#include "symtab.h"
#include "errors.h"

/* The real yylineno comes from the lexer, which is not linked here. */
int yylineno = 1;

static int passed = 0;
static int failed = 0;
static int errors_before = 0;

/* ---------- tiny test framework ---------- */

/* expected_msg is NULL when the test must produce no message. */
static void begin(const char *title, int line, const char *expected_msg)
{
    printf("\n[TEST] %s\n", title);
    if (expected_msg != NULL) {
        printf("  expected: [SEMANTIC ERROR] Line %d: %s\n", line, expected_msg);
    } else {
        printf("  expected: (no message)\n");
    }
    printf("  actual  : ");
    fflush(stdout);
    errors_before = error_count(PHASE_SEMANTIC);
}

/* want_new = number of new errors expected; ok = extra checks on type/value. */
static void end(int want_new, int ok, const char *why)
{
    int got = error_count(PHASE_SEMANTIC) - errors_before;

    if (got == 0) {
        printf("(no message)\n");
    }
    if (got == want_new && ok) {
        printf("  PASS\n");
        passed++;
    } else {
        printf("  FAIL: expected %d new error(s), got %d", want_new, got);
        if (!ok) {
            printf("; %s", why);
        }
        printf("\n");
        failed++;
    }
}

static int same(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

static int is_error(ExprAttr a)
{
    return a.type == T_ERROR;
}

/* Shorthands for building inputs, the way the parser would. */
static ExprAttr I(int v)    { return sem_literal_int(v); }
static ExprAttr F(double v) { return sem_literal_float(v); }
static ExprAttr S(void)     { return sem_literal_string(); }
static ExprAttr BOOLV(void) { return sem_relational("<", I(1), I(2), 0); }
static ExprAttr ERR(void)
{
    ExprAttr e;
    e.type = T_ERROR;
    e.is_const = 0;
    e.value = 0;
    return e;
}

/* ================================================================ */

int main(void)
{
    ExprAttr r;
    Symbol *sym;

    st_init();

    printf("==== Semantic unit tests (docs/04-semantic-rules.md) ====\n");

    /* ---------- 1. Leaves: literals and SUBTOTAL ---------- */

    begin("INT literal 5 is INT, constant, value 5", 1, NULL);
    r = I(5);
    end(0, r.type == T_INT && r.is_const && same(r.value, 5), "wrong sticky note");

    begin("FLOAT literal 2.5 is FLOAT, constant, value 2.5", 1, NULL);
    r = F(2.5);
    end(0, r.type == T_FLOAT && r.is_const && same(r.value, 2.5), "wrong sticky note");

    begin("STRING literal is STRING, not constant", 1, NULL);
    r = S();
    end(0, r.type == T_STRING && !r.is_const, "wrong sticky note");

    begin("SUBTOTAL is FLOAT, not constant", 1, NULL);
    r = sem_subtotal();
    end(0, r.type == T_FLOAT && !r.is_const, "wrong sticky note");

    /* ---------- 2. Valid declarations (set up names for later tests) ---------- */

    begin("ITEM apple PRICE 2.00 QTY 5;  (valid)", 3, NULL);
    sem_declare_item("apple", F(2.00), I(5), 3);
    sym = st_lookup("apple");
    end(0, sym != NULL && sym->kind == SYM_ITEM && sym->initialised == 1,
        "apple not inserted as an initialised item");

    begin("VAR count : INT;  (valid, no initial value)", 4, NULL);
    sem_declare_var("count", T_INT, NULL, 4);
    sym = st_lookup("count");
    end(0, sym != NULL && sym->type == T_INT && sym->initialised == 0,
        "count not inserted, or wrongly marked initialised");

    begin("VAR rate : FLOAT = 7;  (valid: INT widens into FLOAT)", 5, NULL);
    r = I(7);
    sem_declare_var("rate", T_FLOAT, &r, 5);
    sym = st_lookup("rate");
    end(0, sym != NULL && sym->initialised == 1, "rate not inserted as initialised");

    begin("VAR label : STRING = \"Gold\";  (valid)", 6, NULL);
    r = S();
    sem_declare_var("label", T_STRING, &r, 6);
    end(0, st_lookup("label") != NULL, "label not inserted");

    /* ---------- 3. Every error S1 to S16 ---------- */

    begin("S1 undeclared name used as a value", 10, "Undeclared identifier 'banana'");
    r = sem_id_ref("banana", 10);
    end(1, is_error(r), "should return T_ERROR");

    begin("S1 SET on an undeclared name", 11, "Undeclared identifier 'ghost'");
    sem_assign("ghost", I(1), 11);
    end(1, 1, "");

    begin("S2 duplicate declaration (first one is kept)", 12,
          "Duplicate declaration of 'apple' (first declared at line 3)");
    r = I(3);
    sem_declare_var("apple", T_INT, &r, 12);
    sym = st_lookup("apple");
    end(1, sym != NULL && sym->kind == SYM_ITEM && sym->decl_line == 3,
        "the first declaration was replaced");

    begin("S3 FLOAT into INT variable (still inserted)", 13,
          "Type mismatch: cannot assign FLOAT to INT variable 'c2'");
    r = F(2.5);
    sem_declare_var("c2", T_INT, &r, 13);
    end(1, st_lookup("c2") != NULL, "c2 must still be inserted");

    begin("S3 SET STRING into INT variable", 14,
          "Type mismatch: cannot assign STRING to INT variable 'count'");
    sem_assign("count", sem_id_ref("label", 14), 14);
    end(1, 1, "");

    begin("S4 STRING * INT", 15, "Invalid operands to '*': STRING and INT");
    r = sem_arith('*', S(), I(2), 15);
    end(1, is_error(r), "should return T_ERROR");

    begin("S4 unary minus on a STRING", 16,
          "Invalid operand to '-': STRING (expected INT or FLOAT)");
    r = sem_negate(S(), 16);
    end(1, is_error(r), "should return T_ERROR");

    begin("S4 STRING > INT", 17, "Invalid operands to '>': STRING and INT");
    r = sem_relational(">", S(), I(5), 17);
    end(1, is_error(r), "should return T_ERROR");

    begin("S5 INT AND BOOL (left side checked first)", 18,
          "Invalid operand to 'AND': INT (expected BOOL)");
    r = sem_logical("AND", I(1), BOOLV(), 18);
    end(1, is_error(r), "should return T_ERROR");

    begin("S5 NOT on an INT", 19, "Invalid operand to 'NOT': INT (expected BOOL)");
    r = sem_not(I(5), 19);
    end(1, is_error(r), "should return T_ERROR");

    begin("S6 ADD to a variable", 20, "'count' is not an item");
    sem_add("count", I(2), 20);
    end(1, 1, "");

    begin("S6 field access on a variable", 21, "'count' is not an item");
    r = sem_field("count", "price", 21);
    end(1, is_error(r), "should return T_ERROR");

    begin("S7 item name used as a value", 22,
          "Item 'apple' used as a value; use apple.price or apple.qty");
    r = sem_id_ref("apple", 22);
    end(1, is_error(r), "should return T_ERROR");

    begin("S8 SET on an item", 23,
          "Cannot assign to item 'apple'; use ADD to change quantity");
    sem_assign("apple", I(3), 23);
    end(1, 1, "");

    begin("S9 IF condition that is FLOAT", 24, "Condition must be BOOL, found FLOAT");
    sem_condition(sem_subtotal(), 24);
    end(1, 1, "");

    begin("S10 item QTY that is FLOAT", 25, "Quantity must be INT, found FLOAT");
    sem_declare_item("nuts", F(12.90), F(1.5), 25);
    end(1, st_lookup("nuts") != NULL, "nuts must still be inserted");

    begin("S10 ADD ... QTY that is FLOAT", 26, "Quantity must be INT, found FLOAT");
    sem_add("apple", F(1.5), 26);
    end(1, 1, "");

    begin("S11 PRICE that is a STRING", 27, "PRICE must be numeric, found STRING");
    sem_declare_item("pen", S(), I(1), 27);
    end(1, 1, "");

    begin("S11 TAX that is a STRING", 28, "TAX must be numeric, found STRING");
    sem_amount("TAX", S(), 1, 28);
    end(1, 1, "");

    begin("S12 DISCOUNT 120%", 29, "Percentage must be between 0 and 100, found 120");
    sem_amount("DISCOUNT", I(120), 1, 29);
    end(1, 1, "");

    begin("S13 SUBTOTAL / 0 (only the divisor is checked)", 30, "Division by zero");
    r = sem_arith('/', sem_subtotal(), I(0), 30);
    end(1, is_error(r), "should return T_ERROR");

    begin("S14 PRICE -89.00 (unary minus folds to -89)", 31,
          "PRICE must be positive, found -89");
    sem_declare_item("fan", sem_negate(F(89.00), 31), I(1), 31);
    end(1, st_lookup("fan") != NULL, "fan must still be inserted");

    begin("S14 ADD ... QTY 0", 32, "QTY must be positive, found 0");
    sem_add("fan", I(0), 32);
    end(1, 1, "");

    begin("S14 flat DISCOUNT -5", 33, "DISCOUNT must be positive, found -5");
    sem_amount("DISCOUNT", sem_negate(I(5), 33), 0, 33);
    end(1, 1, "");

    begin("S15 REPEAT 2.5 TIMES", 34, "REPEAT count must be INT, found FLOAT");
    sem_repeat_count(F(2.5), 34);
    end(1, 1, "");

    begin("S16 unknown field on an item", 35,
          "Unknown field 'weight' on item 'apple'; expected 'price' or 'qty'");
    r = sem_field("apple", "weight", 35);
    end(1, is_error(r), "should return T_ERROR");

    /* ---------- 4. Cascade rule: T_ERROR in, no message out ---------- */

    begin("Cascade: T_ERROR + 1 stays quiet and returns T_ERROR", 40, NULL);
    r = sem_arith('+', ERR(), I(1), 40);
    end(0, is_error(r), "should return T_ERROR");

    begin("Cascade: VAR x : FLOAT = <error>; is quiet but still inserts x", 41, NULL);
    r = ERR();
    sem_declare_var("x", T_FLOAT, &r, 41);
    end(0, st_lookup("x") != NULL, "x must still be inserted");

    begin("Cascade: condition with T_ERROR stays quiet", 42, NULL);
    sem_condition(ERR(), 42);
    end(0, 1, "");

    begin("Cascade: NOT <error> stays quiet", 43, NULL);
    r = sem_not(ERR(), 43);
    end(0, is_error(r), "should return T_ERROR");

    begin("ADD to undeclared name gives S1 only (no S6)", 44,
          "Undeclared identifier 'banana'");
    sem_add("banana", I(1), 44);
    end(1, 1, "");

    begin("INT OR INT reports only one S5 (left side)", 45,
          "Invalid operand to 'OR': INT (expected BOOL)");
    r = sem_logical("OR", I(1), I(2), 45);
    end(1, is_error(r), "should return T_ERROR");

    begin("Full chain: VAR y : FLOAT = note * 2; gives ONE message", 46,
          "Invalid operands to '*': STRING and INT");
    r = sem_arith('*', sem_id_ref("label", 46), I(2), 46);
    sem_declare_var("y", T_FLOAT, &r, 46);
    end(1, 1, "");

    /* ---------- 5. Things that must NOT give an error ---------- */

    begin("DISCOUNT 0% is allowed", 50, NULL);
    sem_amount("DISCOUNT", I(0), 1, 50);
    end(0, 1, "");

    begin("TAX 100% is allowed", 51, NULL);
    sem_amount("TAX", I(100), 1, 51);
    end(0, 1, "");

    begin("STRING == STRING is allowed and gives BOOL", 52, NULL);
    r = sem_relational("==", S(), S(), 52);
    end(0, r.type == T_BOOL, "should be BOOL");

    begin("SET rate = 3; (INT into FLOAT) is allowed", 53, NULL);
    sem_assign("rate", I(3), 53);
    end(0, 1, "");

    begin("apple.price is FLOAT and apple.qty is INT", 54, NULL);
    r = sem_field("apple", "price", 54);
    {
        ExprAttr q = sem_field("apple", "qty", 54);
        end(0, r.type == T_FLOAT && q.type == T_INT, "wrong field types");
    }

    begin("SUBTOTAL / people (a variable) is NOT flagged: runtime value", 55, NULL);
    r = sem_arith('/', sem_subtotal(), sem_id_ref("count", 55), 55);
    end(0, r.type == T_FLOAT && !r.is_const, "should be FLOAT, not constant");

    begin("IF (SUBTOTAL > 100 AND label == \"Gold\") is valid", 56, NULL);
    r = sem_logical("AND",
                    sem_relational(">", sem_subtotal(), I(100), 56),
                    sem_relational("==", sem_id_ref("label", 56), S(), 56), 56);
    sem_condition(r, 56);
    end(0, r.type == T_BOOL, "should be BOOL");

    /* ---------- 6. Constant folding ---------- */

    begin("7 / 2 folds to INT 3 (INT / INT truncates)", 60, NULL);
    r = sem_arith('/', I(7), I(2), 60);
    end(0, r.type == T_INT && r.is_const && same(r.value, 3), "should be INT 3");

    begin("7.0 / 2 folds to FLOAT 3.5", 61, NULL);
    r = sem_arith('/', F(7.0), I(2), 61);
    end(0, r.type == T_FLOAT && r.is_const && same(r.value, 3.5), "should be FLOAT 3.5");

    begin("2 + 3 * 4 ^ 2 folds to INT 50", 62, NULL);
    r = sem_arith('+', I(2), sem_arith('*', I(3), sem_arith('^', I(4), I(2), 62), 62), 62);
    end(0, r.type == T_INT && r.is_const && same(r.value, 50), "should be INT 50");

    begin("2 ^ -1 folds to INT 0 (INT ^ INT stays INT)", 63, NULL);
    r = sem_arith('^', I(2), sem_negate(I(1), 63), 63);
    end(0, r.type == T_INT && r.is_const && same(r.value, 0), "should be INT 0");

    begin("count + 1 is INT but not constant (variable)", 64, NULL);
    r = sem_arith('+', sem_id_ref("count", 64), I(1), 64);
    end(0, r.type == T_INT && !r.is_const, "should be INT, not constant");

    /* ---------- summary ---------- */

    printf("\n========================================\n");
    printf("Total: %d   PASS: %d   FAIL: %d\n", passed + failed, passed, failed);

    st_free();
    return failed > 0 ? 1 : 0;
}