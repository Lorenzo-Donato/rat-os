/* Runs one C file on the RatVM, outside the game: prints what it prints
 * and exits with its value. For the differential tests.
 *   ratvm file.c */

#include <stdio.h>
#include <stdlib.h>

#include "vm/vm.h"

#define SOURCE_BYTES 65536

int main(int argc, char **argv)
{
    static char source[SOURCE_BYTES];
    static VmResult result;
    FILE *f = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (f == NULL) {
        fprintf(stderr, "usage: ratvm file.c\n");
        return 125;
    }
    source[fread(source, 1, sizeof source - 1, f)] = 0;
    fclose(f);
    vm_run(source, &result);
    fputs(result.output, stdout);
    if (!result.ok) {
        char line[VM_MSG_BYTES + VM_FILE_BYTES + 64];
        vm_format_diag(&result.diag, argv[1], line, sizeof line);
        fprintf(stderr, "%s\n", line);
        return 124;
    }
    return (int)((unsigned)result.exit_code & 0xFFu);
}
