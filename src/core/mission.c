#include "core/mission.h"

#include <stdio.h>
#include <string.h>

const Mission mission_acordar = {
    "acordar",
    "Acordar o terminal",
    "O terminal do setor 7 está mudo. Calcule quantos ratos estão ativos "
    "(2 duplas de 2) e mostre a mensagem de restauração.",
    "#include <stdio.h>\n"
    "\n"
    "int main(void) {\n"
    "    /* Calcule quantos ratos estão ativos e mostre a mensagem. */\n"
    "    int ratos = 0;\n"
    "\n"
    "    printf(\"Terminal restaurado: %d ratos.\\n\", ratos);\n"
    "    return 0;\n"
    "}\n",
    "Terminal restaurado: 4 ratos.\n",
    "int ",
    "Terminal restaurado: 4",
};

/* Shows a string with its line breaks spelled out, for feedback. */
static void show(const char *s, char *out, size_t size)
{
    size_t n = 0;
    for (const char *p = s; *p != 0 && n + 3 < size; p++) {
        if (*p == '\n') {
            out[n++] = '\\';
            out[n++] = 'n';
        } else {
            out[n++] = *p;
        }
    }
    out[n] = 0;
}

void mission_check(const Mission *m, const char *source, MissionReport *rep)
{
    memset(rep, 0, sizeof *rep);
    vm_run(source, &rep->vm);

    if (!rep->vm.ok) {
        char where[VM_MSG_BYTES + 64];
        vm_format_diag(&rep->vm.diag, "missao.c", where, sizeof where);
        rep->status = MISSION_VM_ERROR;
        snprintf(rep->feedback, sizeof rep->feedback, "%s\nCorrija o erro e rode de novo.", where);
        return;
    }
    if (m->must_use != NULL && strstr(source, m->must_use) == NULL) {
        rep->status = MISSION_MISSING_CONCEPT;
        snprintf(rep->feedback, sizeof rep->feedback,
                 "O código precisa usar \"%s\". Confira se as variáveis foram declaradas.", m->must_use);
        return;
    }
    if (m->forbidden != NULL && strstr(source, m->forbidden) != NULL) {
        rep->status = MISSION_HARDCODED;
        snprintf(rep->feedback, sizeof rep->feedback,
                 "O resultado foi escrito direto no texto. Calcule com variáveis e deixe o printf mostrar o valor.");
        return;
    }
    if (strcmp(rep->vm.output, m->expected) != 0) {
        char want[160];
        char got[160];
        show(m->expected, want, sizeof want);
        show(rep->vm.output, got, sizeof got);
        rep->status = MISSION_WRONG_OUTPUT;
        snprintf(rep->feedback, sizeof rep->feedback, "Esperava: %s\nRecebi:   %s", want, got);
        return;
    }
    rep->status = MISSION_PASSED;
    snprintf(rep->feedback, sizeof rep->feedback, "Terminal restaurado em %d passos.", rep->vm.steps);
}
