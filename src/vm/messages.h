#ifndef RATOS_VM_MESSAGES_H
#define RATOS_VM_MESSAGES_H

/* The RatVM writes its messages in Portuguese where they happen, which
 * keeps the code readable. This gives the text, or printf format, in the
 * player's language; one without a translation stays as it is. The unit
 * tests read the sources to check that none is missing. */
const char *vm_text(const char *pt);

/* The whole table, for the tests. English at [1]. */
typedef const char *VmMessage[2];
const VmMessage *vm_messages(int *count);

#endif
