/* Act 11, on interrupts: the entry of the table, the clock and the
 * keyboard of the RatKernel. Like the rest of the act, what passes here is
 * compiled for QEMU as it is (see src/kernel). */
#include "core/campaign_parts.h"
#include "core/kernel_devices.h"

/* --- entrada ------------------------------------------------------------------ */

static const VmFile entrada_files[] = {
    {"aparelhos.h", "#pragma once\n"
                    "#include <stdint.h>\n"
                    "typedef struct {\n"
                    "    uint16_t baixo;\n"
                    "    uint16_t seletor;\n"
                    "    uint16_t tipo;\n"
                    "    uint16_t alto;\n"
                    "} Entrada;\n"
                    "enum { CODIGO = 0x08, INTERRUPCAO = 0x8E00 };\n"
                    "void entrada(Entrada *e, uint32_t rotina);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"aparelhos.h\"\n"
                "int main(void) {\n"
                "    Entrada e = {0};\n"
                "    entrada(&e, (uint32_t)ler());\n"
                "    printf(\"%04X %04X %04X %04X\\n\", e.baixo, e.seletor, e.tipo, e.alto);\n"
                "    return 0;\n"
                "}\n"},
};

static void entrada_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {0x00100040}}, {1, {0x12345678}}, {1, {0x0010FFF0}}, {1, {-1}}, {1, {0x40}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0x100000, 0x7FFFFFF0));
    }
}

static void entrada_expect(const MissionInput *in, char *out, size_t size)
{
    device_entry(in, ENTRY_RIGHT, out, size);
}

/* --- relogio ------------------------------------------------------------------ */

static const VmFile relogio_files[] = {
    {"aparelhos.h", "#pragma once\n"
                    "enum { BATIDAS = 100 };\n"
                    "void relogio(unsigned batidas, char *out);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"aparelhos.h\"\n"
                "int main(void) {\n"
                "    char texto[9];\n"
                "    relogio((unsigned)ler(), texto);\n"
                "    printf(\"%s\\n\", texto);\n"
                "    return 0;\n"
                "}\n"},
};

static void relogio_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {6100}}, {1, {0}}, {1, {99}}, {1, {4509900}}, {1, {9000000}}, {1, {8639999}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 20000000));
    }
}

static void relogio_expect(const MissionInput *in, char *out, size_t size)
{
    device_clock(in, CLOCK_RIGHT, out, size);
}

/* --- tecla -------------------------------------------------------------------- */

static const VmFile tecla_files[] = {
    {"aparelhos.h", "#pragma once\n"
                    "#include <stdbool.h>\n"
                    "enum { SHIFT_ESQUERDO = 42, SHIFT_DIREITO = 54, TECLAS = 58, SOLTOU = 0x80, SEM_LETRA = '#' };\n"
                    "#define TECLADO \"##1234567890-=##qwertyuiop[]\\n#\" \\\n"
                    "    \"asdfghjkl;'`#\\\\zxcvbnm,./#*# \"\n"
                    "char tecla(int codigo, bool *shift);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"aparelhos.h\"\n"
                "int main(void) {\n"
                "    bool shift = false;\n"
                "    int n = ler();\n"
                "    int soma = 0;\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        char c = tecla(ler(), &shift);\n"
                "        if (c != 0) { putchar(c == '\\n' ? '$' : c); }\n"
                "        soma += c;\n"
                "    }\n"
                "    printf(\"\\nShift: %d, soma: %d\\n\", shift, soma);\n"
                "    return 0;\n"
                "}\n"},
};

static void tecla_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {5, 19, 147, 30, 158, 20}},          /* r a t */
        {8, {7, 42, 19, 147, 170, 30, 158, 20}}, /* R a t */
        {6, {5, 54, 2, 182, 3, 28}},             /* shift does nothing to digits */
        {4, {3, 59, 30, 87}},                    /* keys past the end of the table */
        {4, {3, 42, 30, 29}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 4, 20);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        int key = case_pick(rng, 0, 3) == 0 ? (case_pick(rng, 0, 1) == 0 ? KEY_LEFT_SHIFT : KEY_RIGHT_SHIFT) : case_pick(rng, 1, 70);
        case_add(in, case_pick(rng, 0, 2) == 0 ? key | KEY_RELEASED : key);
    }
}

static void tecla_expect(const MissionInput *in, char *out, size_t size)
{
    device_keys(in, (KeyHabit){.shifts = true, .lets_go = true, .once = true}, out, size);
}

const Mission device_missions[DEVICE_MISSIONS] = {
    {
        .id = "entrada", .act = 11, .concept = CONCEPT_BITS,
        .title = {"Quem atende o chamado", "Who answers the call"},
        .brief = {"Peça 6. Quando um aparelho chama, o processador lê numa tabela o endereço da rotina. Preencha *e: baixo e "
                  "alto são as duas metades de 16 bits de rotina, seletor é CODIGO e tipo é INTERRUPCAO.",
                  "Part 6. When a device calls, the processor reads the address of the routine from a table. Fill in *e: "
                  "baixo and alto are the low and high 16 bits of rotina, seletor is CODIGO and tipo is INTERRUPCAO."},
        .hint = {"A metade de baixo é rotina & 0xFFFF; a de cima, rotina >> 16. e é um ponteiro: e->baixo = ...",
                 "The low half is rotina & 0xFFFF; the high one, rotina >> 16. e is a pointer: e->baixo = ..."},
        .starter = "#include \"aparelhos.h\"\n"
                   "\n"
                   "void entrada(Entrada *e, uint32_t rotina) {\n"
                   "    e->baixo = rotina & 0xFFFF;\n"
                   "    e->seletor = CODIGO;\n"
                   "    e->tipo = INTERRUPCAO;\n"
                   "    // E os 16 bits de cima?\n"
                   "}\n",
        .starter_en = "#include \"aparelhos.h\"\n"
                      "\n"
                      "void entrada(Entrada *e, uint32_t rotina) {\n"
                      "    e->baixo = rotina & 0xFFFF;\n"
                      "    e->seletor = CODIGO;\n"
                      "    e->tipo = INTERRUPCAO;\n"
                      "    // What about the high 16 bits?\n"
                      "}\n",
        FILES(entrada_files),
        .make = entrada_make, .expect = entrada_expect, .need = NEED_FREESTANDING, .par = 20,
    },
    {
        .id = "relogio", .act = 11, .concept = CONCEPT_ALGORITHMS,
        .title = {"O relógio do kernel", "The kernel's clock"},
        .brief = {"Peça 7. O relógio interrompe BATIDAS vezes por segundo, e o kernel as conta. Escreva em out as horas desde "
                  "o boot, como 00:01:01, sempre com 8 letras e o '\\0'. Depois de 23:59:59 vem 00:00:00.",
                  "Part 7. The clock interrupts BATIDAS times per second, and the kernel counts them. Write into out the time "
                  "since boot, as in 00:01:01, always 8 letters and the '\\0'. After 23:59:59 comes 00:00:00."},
        .hint = {"Com s = batidas / BATIDAS: horas s / 3600 % 24, minutos s / 60 % 60, segundos s % 60. Cada um vira dois "
                 "algarismos: '0' + n / 10 e '0' + n % 10.",
                 "With s = batidas / BATIDAS: hours s / 3600 % 24, minutes s / 60 % 60, seconds s % 60. Each one becomes two "
                 "digits: '0' + n / 10 and '0' + n % 10."},
        .function = "relogio",
        .starter = "#include \"aparelhos.h\"\n"
                   "\n"
                   "void relogio(unsigned batidas, char *out) {\n"
                   "    unsigned s = batidas / BATIDAS % 60;\n"
                   "    // Só os segundos.\n"
                   "    out[0] = (char)('0' + s / 10);\n"
                   "    out[1] = (char)('0' + s % 10);\n"
                   "    out[2] = 0;\n"
                   "}\n",
        .starter_en = "#include \"aparelhos.h\"\n"
                      "\n"
                      "void relogio(unsigned ticks, char *out) {\n"
                      "    unsigned s = ticks / BATIDAS % 60;\n"
                      "    // Only the seconds.\n"
                      "    out[0] = (char)('0' + s / 10);\n"
                      "    out[1] = (char)('0' + s % 10);\n"
                      "    out[2] = 0;\n"
                      "}\n",
        FILES(relogio_files),
        .make = relogio_make, .expect = relogio_expect, .need = NEED_FREESTANDING, .par = 110,
    },
    {
        .id = "tecla", .act = 11, .concept = CONCEPT_CONDITIONS,
        .title = {"Da tecla à letra", "From key to letter"},
        .brief = {"Peça 8. O teclado manda o número da tecla, e de novo, com o bit SOLTOU, ao soltá-la. Devolva TECLADO[codigo], "
                  "maiúscula se *shift. Devolva 0 ao soltar, nos shifts, em SEM_LETRA e de TECLAS em diante. *shift diz se há "
                  "shift apertado.",
                  "Part 8. The keyboard sends the number of the key, and again, with the bit SOLTOU, on release. Return "
                  "TECLADO[codigo], capital if *shift. Return 0 on release, for shifts, for SEM_LETRA and from TECLAS on. "
                  "*shift tells if shift is down."},
        .hint = {"bool soltou = codigo & SOLTOU; e codigo &= ~SOLTOU; separam as duas informações. Trate os shifts antes de "
                 "olhar soltou: *shift = !soltou. Só as letras de 'a' a 'z' mudam: c - 'a' + 'A'.",
                 "bool released = codigo & SOLTOU; and codigo &= ~SOLTOU; split the two facts. Handle the shifts before "
                 "looking at released: *shift = !released. Only 'a' to 'z' change: c - 'a' + 'A'."},
        .starter = "#include \"aparelhos.h\"\n"
                   "\n"
                   "char tecla(int codigo, bool *shift) {\n"
                   "    bool soltou = (codigo & SOLTOU) != 0;\n"
                   "    if (soltou || codigo >= TECLAS) {\n"
                   "        return 0;\n"
                   "    }\n"
                   "    // E o shift?\n"
                   "    char c = TECLADO[codigo];\n"
                   "    return c == SEM_LETRA ? 0 : c;\n"
                   "}\n",
        .starter_en = "#include \"aparelhos.h\"\n"
                      "\n"
                      "char tecla(int codigo, bool *shift) {\n"
                      "    bool released = (codigo & SOLTOU) != 0;\n"
                      "    if (released || codigo >= TECLAS) {\n"
                      "        return 0;\n"
                      "    }\n"
                      "    // What about shift?\n"
                      "    char c = TECLADO[codigo];\n"
                      "    return c == SEM_LETRA ? 0 : c;\n"
                      "}\n",
        FILES(tecla_files),
        .make = tecla_make, .expect = tecla_expect, .need = NEED_FREESTANDING, .par = 200,
    },
};
