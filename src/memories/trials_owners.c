/* What tries the exercises about who owns a block: Letting Go, Ghost Bytes
 * and Broken Memories. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "memories/trials.h"

/* --- a lantern with owners ------------------------------------------------------------- */

const VmFile trial_refcount_files[2] = {
    {"lanterna.h", "typedef struct {\n"
                   "    int donos;\n"
                   "    int luz;\n"
                   "} Lanterna;\n"
                   "Lanterna *acende(int luz);\n"
                   "Lanterna *pega(Lanterna *l);\n"
                   "int solta(Lanterna *l);\n"},
    {"prova.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"lanterna.h\"\n"
                "int main(void)\n"
                "{\n"
                "    Lanterna *l = acende(ler());\n"
                "    if (l == NULL) {\n"
                "        printf(\"NULL\\n\");\n"
                "        return 0;\n"
                "    }\n"
                "    int luz = l->luz;\n"
                "    int donos = 1;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        if (ler() == 1) {\n"
                "            if (pega(l) != l) {\n"
                "                printf(\"?\\n\");\n"
                "                return 0;\n"
                "            }\n"
                "            donos++;\n"
                "        } else {\n"
                "            donos--;\n"
                "            printf(\"%d \", solta(l));\n"
                "        }\n"
                "    }\n"
                "    while (donos > 0) {\n"
                "        donos--;\n"
                "        printf(\"%d \", solta(l));\n"
                "    }\n"
                "    printf(\"%d %d\\n\", luz, solta(NULL));\n"
                "    return 0;\n"
                "}\n"},
};

/* The light, how many steps, and each: 1 takes it, 0 lets go. The last
 * owner only leaves at the end. */
void trial_refcount_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {5, 0}}, {4, {7, 2, 1, 0}}, {5, {9, 3, 1, 1, 0}}, {5, {3, 3, 1, 0, 1}}};
    if (!FIXED(cases, i, in)) {
        const int n = case_pick(rng, 1, 20);
        int owners = 1;
        case_add(in, case_pick(rng, 1, 100));
        case_add(in, n);
        for (int k = 0; k < n; k++) {
            const int takes = owners == 1 || case_pick(rng, 0, 1);
            owners += takes ? 1 : -1;
            case_add(in, takes);
        }
    }
}

void trial_refcount_expect(const MissionInput *in, char *out, size_t size)
{
    int owners = 1, at = 0;
    for (int i = 2; i < in->count; i++) {
        owners += in->v[i] == 1 ? 1 : -1;
        if (in->v[i] == 0) {
            at += snprintf(out + at, size - (size_t)at, "%d ", owners);
        }
    }
    while (owners > 0) {
        at += snprintf(out + at, size - (size_t)at, "%d ", --owners);
    }
    snprintf(out + at, size - (size_t)at, "%d 0\n", (int)in->v[0]);
}

/* --- a map in the place of another ------------------------------------------------------- */

void trial_swap_owner_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {5, 0}}, {2, {5, 1}}, {2, {0, 1}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -100, 100));
        case_add(in, case_pick(rng, 0, 1));
    }
}

void trial_swap_owner_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d\n", (int)(in->v[1] == 1 ? in->v[0] : 2 * in->v[0]));
}

/* --- a name with its size ------------------------------------------------------------------ */

enum { NAME = 8 };

/* How many bytes arrived, the size they claim, and the letters. */
void trial_trusted_size_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 3, 'r', 'a', 't'}}, {3, {2, 50, 'r'}}, {2, {1, 0}}, {3, {2, -1, 'r'}},
                                  {4, {3, 3, 'r', 'a'}},      {5, {4, 2, 'r', 'a', 't'}}};
    if (!FIXED(cases, i, in)) {
        const int letters = i == 6 ? NAME : i == 7 ? NAME - 1 : case_pick(rng, 1, 12);
        case_add(in, letters + 1);
        case_add(in, i < 8 || case_pick(rng, 0, 2) > 0 ? letters : case_pick(rng, -20, 100));
        for (int k = 0; k < letters; k++) {
            case_add(in, case_pick(rng, 'a', 'z'));
        }
    }
}

void trial_trusted_size_expect(const MissionInput *in, char *out, size_t size)
{
    const int claimed = (int)in->v[1];
    char name[NAME] = "";
    if (claimed < 0 || claimed > in->v[0] - 1 || claimed >= NAME) {
        snprintf(out, size, "-1\n");
        return;
    }
    for (int k = 0; k < claimed; k++) {
        name[k] = (char)in->v[2 + k];
    }
    snprintf(out, size, "%s\n", name);
}
