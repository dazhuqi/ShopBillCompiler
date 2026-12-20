%option yylineno noyywrap nounput noinput

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "y.tab.h"
#include "errors.h"

#define MAX_ID_LEN 31

#define RET_TOK(tok_name) do { \
    if (opt_tokens) { \
        printf("%-5d %-17s %s\n", yylineno, yytext, #tok_name); \
    } \
    return (tok_name); \
} while (0)

static char *dup_truncated_id(const char *src) {
    size_t len = strlen(src);
    size_t keep = (len > MAX_ID_LEN) ? MAX_ID_LEN : len;
    char *copy = (char *)malloc(keep + 1);
    if (!copy) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    memcpy(copy, src, keep);
    copy[keep] = '\0';
    return copy;
}

static char *dup_string_body(const char *src, size_t len) {
    char *copy = (char *)malloc(len + 1);
    if (!copy) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    if (len > 0) {
        memcpy(copy, src, len);
    }
    copy[len] = '\0';
    return copy;
}
%}

DIGIT       [0-9]
LETTER      [A-Za-z_]
ID_CHAR     [A-Za-z0-9_]

%%

[ \t\r]+                { /* skip horizontal whitespace */ }
\n                      { /* yylineno is automatically incremented */ }
"//".*                  { /* skip single-line comment */ }

"BILL"                  { RET_TOK(K_BILL); }
"BEGIN"                 { RET_TOK(K_BEGIN); }
"END"                   { RET_TOK(K_END); }
"VAR"                   { RET_TOK(K_VAR); }
"ITEM"                  { RET_TOK(K_ITEM); }
"PRICE"                 { RET_TOK(K_PRICE); }
"QTY"                   { RET_TOK(K_QTY); }
"SET"                   { RET_TOK(K_SET); }
"ADD"                   { RET_TOK(K_ADD); }
"DISCOUNT"              { RET_TOK(K_DISCOUNT); }
"TAX"                   { RET_TOK(K_TAX); }
"PRINT"                 { RET_TOK(K_PRINT); }
"IF"                    { RET_TOK(K_IF); }
"ELSE"                  { RET_TOK(K_ELSE); }
"REPEAT"                { RET_TOK(K_REPEAT); }
"TIMES"                 { RET_TOK(K_TIMES); }
"WHILE"                 { RET_TOK(K_WHILE); }
"SUBTOTAL"              { RET_TOK(K_SUBTOTAL); }
"AND"                   { RET_TOK(K_AND); }
"OR"                    { RET_TOK(K_OR); }
"NOT"                   { RET_TOK(K_NOT); }
"INT"                   { RET_TOK(K_INT); }
"FLOAT"                 { RET_TOK(K_FLOAT); }
"STRING"                { RET_TOK(K_STRING); }

{DIGIT}+\.{DIGIT}+(\.{DIGIT}+)+ {
    report_error(PHASE_LEXICAL, yylineno, "Malformed number '%s'", yytext);
    yylval.fval = atof(yytext);
    RET_TOK(FLOAT_LIT);
}

{DIGIT}+{LETTER}{ID_CHAR}* {
    report_error(PHASE_LEXICAL, yylineno, "Invalid identifier '%s' (cannot start with a digit)", yytext);
    yylval.sval = strdup(yytext);
    if (!yylval.sval) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    RET_TOK(ID);
}

{DIGIT}+\.{DIGIT}+      {
    yylval.fval = atof(yytext);
    RET_TOK(FLOAT_LIT);
}

{DIGIT}+                {
    yylval.ival = atoi(yytext);
    RET_TOK(INT_LIT);
}

\"[^\"\n]*\"            {
    size_t len = (size_t)yyleng;
    char *body = dup_string_body(yytext + 1, len >= 2 ? len - 2 : 0);
    yylval.sval = body;
    RET_TOK(STRING_LIT);
}

\"[^\"\n]*              {
    size_t len = (size_t)yyleng;
    report_error(PHASE_LEXICAL, yylineno, "Unterminated string literal");
    char *body = dup_string_body(yytext + 1, len >= 1 ? len - 1 : 0);
    yylval.sval = body;
    RET_TOK(STRING_LIT);
}

{LETTER}{ID_CHAR}*      {
    if ((size_t)yyleng > MAX_ID_LEN) {
        report_error(PHASE_LEXICAL, yylineno, "Identifier too long (max %d)", MAX_ID_LEN);
        yylval.sval = dup_truncated_id(yytext);
    } else {
        yylval.sval = strdup(yytext);
        if (!yylval.sval) {
            fprintf(stderr, "Out of memory\n");
            exit(1);
        }
    }
    RET_TOK(ID);
}

"=="                    { RET_TOK(EQ); }
"!="                    { RET_TOK(NE); }
"<="                    { RET_TOK(LE); }
">="                    { RET_TOK(GE); }

"+"                     { RET_TOK(PLUS); }
"-"                     { RET_TOK(MINUS); }
"*"                     { RET_TOK(MUL); }
"/"                     { RET_TOK(DIV); }
"^"                     { RET_TOK(POW); }
"<"                     { RET_TOK(LT); }
">"                     { RET_TOK(GT); }
"="                     { RET_TOK(ASSIGN); }
"%"                     { RET_TOK(PERCENT); }
"."                     { RET_TOK(DOT); }
":"                     { RET_TOK(COLON); }
";"                     { RET_TOK(SEMI); }
","                     { RET_TOK(COMMA); }
"("                     { RET_TOK(LPAREN); }
")"                     { RET_TOK(RPAREN); }
"{"                     { RET_TOK(LBRACE); }
"}"                     { RET_TOK(RBRACE); }

.                       {
    report_error(PHASE_LEXICAL, yylineno, "Invalid character '%s'", yytext);
}

%%
