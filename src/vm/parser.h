#ifndef RATOS_VM_PARSER_H
#define RATOS_VM_PARSER_H

#include "vm/program.h"

/* Internal to the RatVM: fills vm_prog from the files in vm_src. Both
 * stop through vm_src.escape on the first error. */
void vm_parse_unit(int file);   /* one translation unit */
void vm_link_program(void);     /* every function called is defined */

#endif
