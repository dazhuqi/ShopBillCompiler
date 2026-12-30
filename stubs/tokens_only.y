/*
 * tokens_only.y - STUB parser for testing the lexer (Member 1).
 *
 * Gives lexer.l a y.tab.h before the real src/parser.y exists.
 * The grammar accepts any tokens in any order, so it never reports
 * a syntax error. Tokens come from docs/02-tokens.md.
 */

%code requires { #include "common.h" }

%{
#include "errors.h"

int yylex(void);
void yyerror(const char *msg);
%}

%union {
    int      ival;
    double   fval;
    char    *sval;
    int      dtype;
    ExprAttr attr;
}

/* Keywords */
%token K_BILL K_BEGIN K_END K_VAR K_ITEM K_PRICE K_QTY K_SET K_ADD
%token K_DISCOUNT K_TAX K_PRINT K_IF K_ELSE K_REPEAT K_TIMES K_WHILE
%token K_SUBTOTAL K_AND K_OR K_NOT K_INT K_FLOAT K_STRING

/* Identifiers and constants: these carry a value in yylval */
%token <ival> INT_LIT
%token <fval> FLOAT_LIT
%token <sval> STRING_LIT ID

/* Operators and delimiters */
%token PLUS MINUS MUL DIV POW
%token EQ NE LT GT LE GE
%token ASSIGN PERCENT DOT COLON SEMI COMMA
%token LPAREN RPAREN LBRACE RBRACE

%%

input : /* empty */
      | input token
      ;

token : K_BILL | K_BEGIN | K_END | K_VAR | K_ITEM | K_PRICE | K_QTY
      | K_SET | K_ADD | K_DISCOUNT | K_TAX | K_PRINT | K_IF | K_ELSE
      | K_REPEAT | K_TIMES | K_WHILE | K_SUBTOTAL | K_AND | K_OR | K_NOT
      | K_INT | K_FLOAT | K_STRING
      | INT_LIT { } | FLOAT_LIT { } | STRING_LIT { } | ID { }
      | PLUS | MINUS | MUL | DIV | POW
      | EQ | NE | LT | GT | LE | GE
      | ASSIGN | PERCENT | DOT | COLON | SEMI | COMMA
      | LPAREN | RPAREN | LBRACE | RBRACE
      ;

%%

void yyerror(const char *msg) {
    report_error(PHASE_SYNTAX, yylineno, "%s", msg);
}
