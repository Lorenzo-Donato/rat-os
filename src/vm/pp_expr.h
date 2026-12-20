#ifndef RATOS_PP_EXPR_H
#define RATOS_PP_EXPR_H

/* The controlling expression of an #if or #elif, after defined() and the
 * macros were replaced: an integer constant expression in C's operators.
 * Identifiers that are left are 0, as the C preprocessor says. */

typedef enum { PP_OK, PP_BAD, PP_DIVIDE } PpError;

/* Evaluates text into value. PP_BAD: malformed; PP_DIVIDE: divided by 0. */
PpError pp_eval(const char *text, long long *value);

#endif
