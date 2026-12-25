#ifndef RATOS_TRIALS_H
#define RATOS_TRIALS_H

/* For each mission: two programs that think differently and both pass,
 * and one that is almost right, with what the feedback must mention. */
typedef struct {
    const char *id;
    const char *good[2];
    const char *wrong;
    const char *mentions;
} Trial;

#define MAIN(body) "#include <stdio.h>\n#include <stdlib.h>\nint main(void) {\n" body "\nreturn 0;\n}\n"
#define READ "int n = ler(); int v[20]; for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
#define SHOW "for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); } printf(\"\\n\");"

/* Bits, callbacks, Data-Oriented Design and the rest of advanced C. */
#define ADVANCED_TRIALS 23
extern const Trial advanced_trials[ADVANCED_TRIALS];
/* What a function receives; char * and char **. */
#define POINTING_TRIALS 11
extern const Trial pointing_trials[POINTING_TRIALS];
/* The player's part of the RatKernel. */
#define KERNEL_TRIALS 22
extern const Trial kernel_trials[KERNEL_TRIALS];

#endif
