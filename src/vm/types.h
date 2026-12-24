#ifndef RATOS_VM_TYPES_H
#define RATOS_VM_TYPES_H

#include "vm/program.h"

/* Internal to the parser: the types a program names, with its structs,
 * enums and typedefs. Names are seen by the file that declares them; a
 * struct may come from the same header in several files. */

void types_unit_begin(void);

bool at_type(void);        /* the current token starts a type */
VmType parse_base(void);   /* int, char, struct S, a typedef...; "const" is skipped */
VmType parse_stars(VmType base); /* the '*' of one declarator */
VmType parse_type(void);   /* both */
/* "(*name)(int, int)", after a type and its '(': a pointer to a function. */
typedef struct {
    char name[VM_NAME_BYTES]; /* "" when it may have none */
    VmType type;
    bool fixed;               /* "(*const name)" */
    bool sized;               /* "(*name[4])": an array of them; length 0 for "[]" */
    int length;
    int line, col;
} Callback;
void parse_callback(VmType returns, bool named, Callback *out);
VmType callback_type(const FuncEntry *fn); /* of the address of this function */
bool parse_ellipsis(void);  /* "..." */

void parse_typedef(void);  /* after the word, up to its ';' */

const char *type_name(VmType t);
int type_alignment(VmType t);
int type_bytes(VmType t);  /* stops the program for void and unfinished structs */
VmType pointer_to(VmType t, int line, int col);
const VmField *type_field(VmType t, const char *name); /* NULL if there is none */

/* A constant of an enum. False if the name is not one. */
bool type_constant(const char *name, int32_t *value);

/* "[4]", "[]" or "[8][8]" after a name; length 0 for "[]". */
void parse_dimensions(int *length, int *row);

#endif
