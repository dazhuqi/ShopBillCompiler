#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "common.h"

/* Expressions: each returns the result attribute, or T_ERROR on failure. */
ExprAttr sem_literal_int(int v);
ExprAttr sem_literal_float(double v);
ExprAttr sem_literal_string(void);
ExprAttr sem_subtotal(void);
ExprAttr sem_id_ref(const char *name, int line);                            /* S1, S7 */
ExprAttr sem_field(const char *item, const char *field, int line);          /* S1, S6, S16 */
ExprAttr sem_arith(char op, ExprAttr a, ExprAttr b, int line);              /* S4, S13 */
ExprAttr sem_negate(ExprAttr a, int line);                                  /* S4 */
ExprAttr sem_relational(const char *op, ExprAttr a, ExprAttr b, int line);  /* S4 */
ExprAttr sem_logical(const char *op, ExprAttr a, ExprAttr b, int line);     /* S5 */
ExprAttr sem_not(ExprAttr a, int line);                                     /* S5 */

/* Statements */
void sem_declare_var(const char *name, DataType t, ExprAttr *init, int line);    /* S2, S3; init is NULL if none */
void sem_declare_item(const char *name, ExprAttr price, ExprAttr qty, int line); /* S2, S10, S11, S14 */
void sem_assign(const char *name, ExprAttr v, int line);                         /* S1, S3, S8 */
void sem_add(const char *item, ExprAttr qty, int line);                          /* S1, S6, S10, S14 */
void sem_amount(const char *stmt, ExprAttr v, int is_percent, int line);         /* S11, S12; flat DISCOUNT: S14 */
void sem_condition(ExprAttr c, int line);                                        /* S9 */
void sem_repeat_count(ExprAttr c, int line);                                     /* S15 */

#endif
