/* Minimal diagnostic declarations for the P1 integer-only smoke test. */
#pragma once
typedef struct ProbeDiagnostic FILE;
extern FILE *stderr;
int fprintf(FILE *, const char *, ...);
FILE *freopen(const char *, const char *, FILE *);
void setlinebuf(FILE *);
