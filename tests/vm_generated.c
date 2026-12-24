/* Generate bounded C17 programs. All arithmetic in the oracle is unsigned
 * 32-bit, with nonzero divisors and shift counts below 32. */
#include "vm/vm.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t draw(uint32_t *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state >> 8;
}

static uint32_t word(uint32_t *state)
{
    uint32_t high = draw(state) << 8;
    return high | (draw(state) & 255u);
}

/* A bounded block of control flow: if/else, a for with an if inside, a
 * switch, a do/while and a loop made with goto. It is appended to code, and the oracle x does
 * exactly the same, step by step. place is the variable it works on. */
static void control(uint32_t *state, uint32_t *x, const char *place, char *code, size_t *used, size_t size)
{
    unsigned shape = draw(state) % 5;
    int n = 0;
    switch (shape) {
    case 0:
        *x = (*x & 1u) ? *x + 3u : *x >> 1;
        n = snprintf(code + *used, size - *used,
            "if (%s & 1u) { %s += 3u; } else { %s >>= 1; }\n", place, place, place);
        break;
    case 1: {
        unsigned rounds = 1 + draw(state) % 4;
        for (unsigned i = 0; i < rounds; i++) {
            if (*x & (1u << (i & 31u))) {
                *x ^= 0x9e3779b9u + i;
            } else {
                *x += i * 3u;
            }
        }
        n = snprintf(code + *used, size - *used,
            "for (unsigned i = 0; i < %uu; i++) { if (%s & (1u << (i & 31u))) { %s ^= 0x9e3779b9u + i; }"
            " else { %s += i * 3u; } }\n", rounds, place, place, place);
        break;
    }
    case 2:
        switch (*x % 3u) {
        case 0: *x += 11u; break;
        case 1: *x ^= 0x55u; break;
        default: *x *= 3u; break;
        }
        n = snprintf(code + *used, size - *used,
            "switch (%s %% 3u) { case 0: %s += 11u; break; case 1: %s ^= 0x55u; break;"
            " default: %s *= 3u; break; }\n", place, place, place, place);
        break;
    case 3: {
        /* goes into the first turn past the middle, and leaves from two loops */
        unsigned rounds = 1 + draw(state) % 4;
        unsigned g = 0;
        bool skip = (*x & 4u) != 0;
        for (; g < rounds; g++, skip = false) {
            if (!skip) *x += 7u;
            *x ^= g + 1u;
            if (*x % 11u == 0) break;
        }
        n = snprintf(code + *used, size - *used,
            "unsigned g = 0; if (%s & 4u) goto middle; again: while (1) { while (g < %uu) { %s += 7u; middle: %s ^= g + 1u;"
            " if (%s %% 11u == 0) goto out; g++; goto again; } goto out; } out:;\n",
            place, rounds, place, place, place);
        break;
    }
    default: {
        unsigned rounds = 2 + draw(state) % 3;
        unsigned k = 0;
        do {
            *x = (*x & 1u) ? *x + k : *x >> 1;
            k++;
        } while (k < rounds);
        n = snprintf(code + *used, size - *used,
            "unsigned k = 0; do { %s = (%s & 1u) ? %s + k : %s >> 1; k++; } while (k < %uu);\n",
            place, place, place, place, rounds);
        break;
    }
    }
    if (n > 0) {
        *used += (size_t)n;
    }
}

static int check(uint32_t seed, FILE *source)
{
    static VmResult result;
    static const char *const ops[] = {"+", "-", "*", "/", "%", "<<", ">>", "&", "^", "|"};
    static const char *const places[] = {"x", "v[1]", "*(v+1)", "v[1]", "u.value", "x", "b.val", "v[1]"};
    uint32_t state = seed;
    uint32_t x = word(&state);
    unsigned depth = 2 + draw(&state) % 10;
    unsigned mode = draw(&state) % 8;
    const char *lhs = places[mode];
    static const char *const decls[] = {
        "unsigned x;", "unsigned v[2];", "unsigned v[2];",
        "unsigned *v = malloc(2 * sizeof(unsigned));",
        "union Data { unsigned value; char bytes[4]; }; union Data u; _Static_assert(sizeof(union Data) == 4, \"size\");",
        "unsigned x; bool bits[2];",
        "struct Box { short tag; unsigned val; }; struct Box b = {-7, 0};",
        "unsigned v[2] = {0, 0}; unsigned short half = 0;"
    };
    char code[2048], expected[48];
    size_t used = (size_t)snprintf(code, sizeof code,
        "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdbool.h>\n"
        "unsigned id(unsigned a) { return a; }\nint main(void) { %s %s = %uu;\n",
        decls[mode], lhs, (unsigned)x);
    for (unsigned i = 0; i < depth; ++i) {
        unsigned op = draw(&state) % 10;
        uint32_t y = word(&state);
        if (op == 3 || op == 4) y |= 1u;
        if (op == 5 || op == 6) y &= 31u;
        switch (op) {
        case 0: x += y; break;
        case 1: x -= y; break;
        case 2: x *= y; break;
        case 3: x /= y; break;
        case 4: x %= y; break;
        case 5: x <<= y; break;
        case 6: x >>= y; break;
        case 7: x &= y; break;
        case 8: x ^= y; break;
        case 9: x |= y; break;
        }
        if (draw(&state) % 2) {
            used += (size_t)snprintf(code + used, sizeof code - used,
                "%s %s= 0x%xU;\n", lhs, ops[op], (unsigned)y);
        } else {
            used += (size_t)snprintf(code + used, sizeof code - used,
                "%s = id(%s %s %uu);\n", lhs, lhs, ops[op], (unsigned)y);
        }
        if (used >= sizeof code) return 2;
    }
    control(&state, &x, lhs, code, &used, sizeof code);
    if (used >= sizeof code) return 2;
    if (mode == 4) {
        unsigned rounds = 1 + draw(&state) % 7;
        for (unsigned i = 0; i < rounds; ++i) x = (x & 1u) ? x + i : x >> 1;
        used += (size_t)snprintf(code + used, sizeof code - used,
            "for (unsigned i=0; i<%uu; i++) { if (u.value & 1u) { u.value += i; }"
            " else { u.value >>= 1; } }\n", rounds);
        if (used >= sizeof code) return 2;
    }
    if (mode == 5) {
        unsigned bit = draw(&state) % 32;
        /* Leave the bit in place to catch truncation to a byte before conversion. */
        unsigned set = (x >> bit) & 1u;
        x = (x << 1) | set;
        used += (size_t)snprintf(code + used, sizeof code - used,
            "#define BIT_AT(v,n) ((v) & (1u << (n)))\n"
            "bits[0] = BIT_AT(x, %u); bits[1] = !bits[0];\n"
            "x = (x << 1) | (unsigned)!bits[1];\n#undef BIT_AT\n", bit);
        if (used >= sizeof code) return 2;
    }
    if (mode == 7) {
        uint16_t half = (uint16_t)(x ^ (x >> 16));
        x ^= (uint32_t)half;
        used += (size_t)snprintf(code + used, sizeof code - used,
            "half = (unsigned short)(v[1] ^ (v[1] >> 16)); v[1] ^= (unsigned)half;\n"
            "v[0] = v[1]; memcpy(&v[1], &v[0], sizeof(unsigned));\n");
        if (used >= sizeof code) return 2;
    }
    int n = snprintf(code + used, sizeof code - used,
        "printf(\"%%u %%d\", %s, %s > 2147483647); %s return 0; }\n",
        lhs, lhs, mode == 3 ? "free(v);" : "");
    if (n < 0 || (size_t)n >= sizeof code - used) return 2;
    snprintf(expected, sizeof expected, "%u %d", (unsigned)x, x > INT32_MAX);
    vm_run(code, &result);
    if (result.ok && !result.leaked_blocks && !result.exit_code && !strcmp(expected, result.output)) {
        if (source) {
            fprintf(source, "#define main run%u\n#define id id%u\n%s#undef id\n#undef main\n",
                    (unsigned)seed, (unsigned)seed, code);
            puts(result.output);
        }
        return 0;
    }
    fprintf(stderr, "seed %u expected [%s] got [%s] %s\n%s", (unsigned)seed,
            expected, result.output, result.ok ? "" : result.diag.msg, code);
    return 1;
}

static uint32_t argument(const char *text)
{
    char *end;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    if (errno || end == text || *end || text[0] == '-' || (uint32_t)value != value) {
        fprintf(stderr, "Expected a 32-bit unsigned integer\n");
        exit(2);
    }
    return (uint32_t)value;
}

/* Compile malformed as well as balanced input. A diagnostic must leave
 * the next compilation usable, even though the parser exits by longjmp. */
static int nesting(void)
{
    static VmResult r;
    static char code[16384];
    const char *prefix[] = {"(", "!", "{", "struct {"};
    for (int i = 0; i < 4; ++i) {
        for (int closed = 0; closed <= 1; ++closed) {
            int count = i == 3 ? 300 : 5000;
            strcpy(code, i == 3 ? "" : i == 2 ? "int main(void){" : "int main(void){return ");
            char *p = code + strlen(code);
            for (int j = 0; j < count; ++j) {
                strcpy(p, prefix[i]);
                p += strlen(prefix[i]);
                if (j % 80 == 79) *p++ = '\n';
            }
            strcpy(p, i == 3 ? "int x;" : i == 2 ? "return 1;" : "1");
            p += strlen(p);
            if (closed && i != 1) {
                while (count-- > 0) {
                    strcpy(p, i == 3 ? "} f;" : i == 2 ? "}" : ")");
                    p += strlen(p);
                }
            }
            strcpy(p, ";}");
            vm_run(code, &r);
            if (r.ok || !strstr(r.diag.msg, "aninhamento")) {
                fprintf(stderr, "nesting %d: %s\n", i, r.diag.msg);
                return 1;
            }
            vm_run("int main(void){return !!(1);}", &r);
            if (!r.ok || r.exit_code != 1) return 1;
        }
    }
    /* Reproducible mixtures of unary operators, parentheses and truncations. */
    uint32_t state = 91;
    for (int i = 0; i < 256; ++i) {
        strcpy(code, "int main(void){return ");
        char *p = code + strlen(code);
        int open = 0;
        int n = 1 + (int)(draw(&state) % 1000u);
        while (n-- > 0) {
            *p = "(!~"[draw(&state) % 3u];
            if (*p++ == '(') ++open;
        }
        *p++ = '1';
        while (open-- > 0) *p++ = ')';
        strcpy(p, ";}");
        if (i % 2) code[22 + draw(&state) % (strlen(code) - 22)] = 0;
        vm_run(code, &r);
        if ((i % 2 && r.ok) || (!r.ok && !r.diag.msg[0])) return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (nesting()) return 1;
    unsigned count = argc > 1 ? argument(argv[1]) : 1024;
    uint32_t seed = argc > 2 ? argument(argv[2]) : 1;
    if (!count || argc > 4 || count - 1 > UINT32_MAX - seed) return 2;
    /* Optional third argument emits one translation unit for a native
     * compiler. stdout then contains the corresponding RatVM output. */
    FILE *source = argc == 4 ? fopen(argv[3], "wx") : NULL;
    if (argc == 4 && !source) return 2;
    if (source) fprintf(source, "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n");
    for (unsigned i = 0; i < count; ++i) {
        int status = check(seed + i, source);
        if (status) {
            if (source) fclose(source);
            return status;
        }
    }
    if (source) {
        fprintf(source, "int main(void) {\n");
        for (unsigned i = 0; i < count; ++i) {
            fprintf(source, "if (run%u()) return 1;\nputchar('\\n');\n", (unsigned)(seed + i));
        }
        fprintf(source, "return 0; }\n");
        return fclose(source) != 0;
    }
    printf("%u generated programs passed from seed %u\n", count, (unsigned)seed);
    return 0;
}
