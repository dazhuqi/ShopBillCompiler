%code requires {
#include "common.h"
}

%{
#include <stdlib.h>
#include "errors.h"
#include "semantic.h"

int yylex(void);
void yyerror(const char *msg);
%}

%define parse.error verbose

%union {
    int      ival;
    double   fval;
    char    *sval;
    int      dtype;
    ExprAttr attr;
}

%destructor { free($$); } <sval>

%token K_BILL K_BEGIN K_END K_VAR K_ITEM K_PRICE K_QTY K_SET K_ADD
%token K_DISCOUNT K_TAX K_PRINT K_IF K_ELSE K_REPEAT K_TIMES K_WHILE
%token K_SUBTOTAL K_AND K_OR K_NOT K_INT K_FLOAT K_STRING

%token <ival> INT_LIT
%token <fval> FLOAT_LIT
%token <sval> STRING_LIT ID

%token PLUS MINUS MUL DIV POW
%token EQ NE LT GT LE GE
%token ASSIGN PERCENT DOT COLON SEMI COMMA
%token LPAREN RPAREN LBRACE RBRACE

%type <attr> expr
%type <dtype> type

%left K_OR
%left K_AND
%precedence K_NOT
%nonassoc EQ NE LT GT LE GE
%left PLUS MINUS
%left MUL DIV
%precedence UMINUS
%right POW

%%

program
    : K_BILL STRING_LIT K_BEGIN stmt_list K_END
      {
          free($2);
      }
    ;

stmt_list
    : stmt_list stmt
    | %empty
    ;

stmt
    : var_decl
    | item_decl
    | assign_stmt
    | add_stmt
    | discount_stmt
    | tax_stmt
    | print_stmt
    | if_stmt
    | repeat_stmt
    | while_stmt
    | error SEMI
      {
          yyerrok;
      }
    ;

var_decl
    : K_VAR ID COLON type SEMI
      {
          sem_declare_var($2, (DataType)$4, NULL, yylineno);
          free($2);
      }
    | K_VAR ID COLON type ASSIGN expr SEMI
      {
          sem_declare_var($2, (DataType)$4, &$6, yylineno);
          free($2);
      }
    ;

type
    : K_INT    { $$ = T_INT; }
    | K_FLOAT  { $$ = T_FLOAT; }
    | K_STRING { $$ = T_STRING; }
    ;

item_decl
    : K_ITEM ID K_PRICE expr K_QTY expr SEMI
      {
          sem_declare_item($2, $4, $6, yylineno);
          free($2);
      }
    | K_ITEM ID K_PRICE expr K_QTY expr K_DISCOUNT expr PERCENT SEMI
      {
          sem_declare_item($2, $4, $6, yylineno);
          sem_amount("DISCOUNT", $8, 1, yylineno);
          free($2);
      }
    ;

assign_stmt
    : K_SET ID ASSIGN expr SEMI
      {
          sem_assign($2, $4, yylineno);
          free($2);
      }
    ;

add_stmt
    : K_ADD ID K_QTY expr SEMI
      {
          sem_add($2, $4, yylineno);
          free($2);
      }
    ;

discount_stmt
    : K_DISCOUNT expr PERCENT SEMI
      {
          sem_amount("DISCOUNT", $2, 1, yylineno);
      }
    | K_DISCOUNT expr SEMI
      {
          sem_amount("DISCOUNT", $2, 0, yylineno);
      }
    ;

tax_stmt
    : K_TAX expr PERCENT SEMI
      {
          sem_amount("TAX", $2, 1, yylineno);
      }
    ;

print_stmt
    : K_PRINT print_list SEMI
    ;

print_list
    : print_list COMMA expr
    | expr
    ;

if_stmt
    : if_head block opt_else
    ;

if_head
    : K_IF LPAREN expr RPAREN
      {
          sem_condition($3, yylineno);
      }
    ;

opt_else
    : K_ELSE block
    | %empty
    ;

repeat_stmt
    : repeat_head block
    ;

repeat_head
    : K_REPEAT expr K_TIMES
      {
          sem_repeat_count($2, yylineno);
      }
    ;

while_stmt
    : while_head block
    ;

while_head
    : K_WHILE LPAREN expr RPAREN
      {
          sem_condition($3, yylineno);
      }
    ;

block
    : LBRACE stmt_list RBRACE
    ;

expr
    : expr K_OR expr           { $$ = sem_logical("OR", $1, $3, yylineno); }
    | expr K_AND expr          { $$ = sem_logical("AND", $1, $3, yylineno); }
    | K_NOT expr               { $$ = sem_not($2, yylineno); }
    | expr EQ expr             { $$ = sem_relational("==", $1, $3, yylineno); }
    | expr NE expr             { $$ = sem_relational("!=", $1, $3, yylineno); }
    | expr LT expr             { $$ = sem_relational("<", $1, $3, yylineno); }
    | expr GT expr             { $$ = sem_relational(">", $1, $3, yylineno); }
    | expr LE expr             { $$ = sem_relational("<=", $1, $3, yylineno); }
    | expr GE expr             { $$ = sem_relational(">=", $1, $3, yylineno); }
    | expr PLUS expr           { $$ = sem_arith('+', $1, $3, yylineno); }
    | expr MINUS expr          { $$ = sem_arith('-', $1, $3, yylineno); }
    | expr MUL expr            { $$ = sem_arith('*', $1, $3, yylineno); }
    | expr DIV expr            { $$ = sem_arith('/', $1, $3, yylineno); }
    | expr POW expr            { $$ = sem_arith('^', $1, $3, yylineno); }
    | MINUS expr %prec UMINUS  { $$ = sem_negate($2, yylineno); }
    | LPAREN expr RPAREN       { $$ = $2; }
    | INT_LIT                  { $$ = sem_literal_int($1); }
    | FLOAT_LIT                { $$ = sem_literal_float($1); }
    | STRING_LIT               { $$ = sem_literal_string(); free($1); }
    | ID                       { $$ = sem_id_ref($1, yylineno); free($1); }
    | ID DOT ID                { $$ = sem_field($1, $3, yylineno); free($1); free($3); }
    | K_SUBTOTAL               { $$ = sem_subtotal(); }
    ;

%%

void yyerror(const char *msg) {
    report_error(PHASE_SYNTAX, yylineno, "%s", msg);
}
