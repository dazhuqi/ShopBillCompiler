#include "errors.h"

#include <stdarg.h>
#include <stdio.h>

int opt_tokens = 0;

static int phase_counts[3] = {0, 0, 0};

const char * type_name(DataType t) {
  switch (t)
  {
    case T_INT: return "INT";
    case T_FLOAT: return "FLOAT";
    case T_STRING: return "STRING";
    case T_BOOL: return "BOOL";
    case T_ITEM: return "ITEM";
    case T_ERROR: return "ERROR";
    default: return "UNKNOWN";
  }
}

static const char *phase_label(ErrorPhase phase) {
  switch (phase) {
    case PHASE_LEXICAL: return "LEXICAL ERROR";
    case PHASE_SYNTAX: return "SYNTAX ERROR";
    case PHASE_SEMANTIC: return "SEMANTIC ERROR";
    default: return "ERROR";
  }
}

void report_error(ErrorPhase phase, int line, const char *fmt, ...) {
  va_list args;

  if (phase >= PHASE_LEXICAL && phase <= PHASE_SEMANTIC) {
    phase_counts[phase]++;
  }

  printf("[%s] Line %d: ", phase_label(phase), line);
  va_start(args, fmt);
  vprintf(fmt, args);
  va_end(args);
  putchar('\n');
}

int error_count(ErrorPhase phase) {
  if (phase >= PHASE_LEXICAL && phase <= PHASE_SEMANTIC) {
    return phase_counts[phase];
  }
  return 0;
}

void print_summary(void) {
  int lex_err = phase_counts[PHASE_LEXICAL];
  int syn_err = phase_counts[PHASE_SYNTAX];
  int sem_err = phase_counts[PHASE_SEMANTIC];
  int total   = lex_err + syn_err + sem_err;

  printf("----------------------------------------\n");
  printf("Lexical errors : %d\n", lex_err);
  printf("Syntax errors  : %d\n", syn_err);
  printf("Semantic errors: %d\n", sem_err);
  if (total == 0) {
    printf("Result: COMPILATION SUCCESSFUL\n");
  } else {
    printf("Result: COMPILATION FAILED\n");
  }
}