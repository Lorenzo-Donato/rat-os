/* threads.h: work split in two, results by pointer and by return, and a
 * total every thread adds to under a mutex. */
#include <stdio.h>
#include <stdlib.h>
#include <threads.h>

typedef struct {
    const int *v;
    int from, to;
    int sum;
} Part;

static mtx_t door;
static int total;

int add_part(void *arg)
{
    Part *p = arg;
    p->sum = 0;
    for (int i = p->from; i < p->to; i++) {
        p->sum += p->v[i];
    }
    return p->to - p->from;
}

int add_total(void *arg)
{
    int *many = arg;
    for (int i = 0; i < *many; i++) {
        mtx_lock(&door);
        total++;
        mtx_unlock(&door);
    }
    return 0;
}

int main(void)
{
    int v[6] = {4, 8, 15, 16, 23, 42};
    Part parts[2] = {{v, 0, 3, 0}, {v, 3, 6, 0}};
    thrd_t t[2];
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&t[i], add_part, &parts[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        int done = 0;
        thrd_join(t[i], &done);
        count += done;
    }
    printf("%d of %d values\n", parts[0].sum + parts[1].sum, count);

    int *many = malloc(sizeof(int));
    *many = 50;
    mtx_init(&door, mtx_plain);
    for (int i = 0; i < 2; i++) {
        thrd_create(&t[i], add_total, many);
    }
    mtx_lock(&door);
    total += 1000;
    mtx_unlock(&door);
    for (int i = 0; i < 2; i++) {
        thrd_join(t[i], NULL);
    }
    mtx_destroy(&door);
    free(many);
    printf("%d\n", total);
    return total % 7;
}
