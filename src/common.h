#ifndef COMMON_H
#define COMMON_H

typedef enum { T_INT, T_FLOAT, T_STRING, T_BOOL, T_ITEM, T_ERROR } DataType;
typedef enum { SYM_VAR, SYM_ITEM } SymKind;
typedef enum { PHASE_LEXICAL, PHASE_SYNTAX, PHASE_SEMANTIC } ErrorPhase;

typedef struct {
  DataType type;
  int is_const; // 1 -> built from literals
  double value; 
} ExprAttr;

const char *type_name(DataType t);

extern int yylineno;
extern int opt_tokens;

#endif