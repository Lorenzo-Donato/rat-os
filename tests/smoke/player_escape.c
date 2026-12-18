#include <stdio.h>
#include <stdlib.h>

/* Code that tries to reach the host: the VM must refuse it. */
int main(void)
{
    system("echo escaped");
    return 0;
}
