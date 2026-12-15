#ifndef ERRORS_H
#define ERRORS_H

#include "common.h"

void report_error(ErrorPhase phase, int line, const char *fmt, ...);
int error_count(ErrorPhase phase);
void print_summary(void);

#endif