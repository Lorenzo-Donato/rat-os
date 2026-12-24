/* What R-07 knows about texts, char * and char **. */
#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"
#include "core/teaching_parts.h"

/* --- tamanho -------------------------------------------------------------------- */

static void tamanho_print(const MissionInput *in, int n, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    snprintf(out, size, "[%s] Letras: %d\n", s, n);
}

OUTPUT(tamanho_all) { tamanho_print(in, 23, out, size); }
OUTPUT(tamanho_with_end) { tamanho_print(in, (int)in->v[0] + 1, out, size); }

static const Slip tamanho_slips[] = {
    {tamanho_all,
     {"As casas depois do '\\0' ainda são do texto?", "Are the cells after the '\\0' still part of the text?"},
     {"O laço passou pelo '\\0' e contou os restos. O texto acaba no primeiro 0: pare nele.",
      "The loop went past the '\\0' and counted the leftovers. The text ends at the first 0: stop there."}},
    {tamanho_with_end,
     {"O '\\0' é uma letra?", "Is the '\\0' a letter?"},
     {"Veio 1 a mais: o '\\0' ocupa uma casa, mas não é letra.", "It is 1 too many: the '\\0' takes a cell, but is no letter."}},
};

static void tamanho_explain(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    snprintf(out, size, tell_english() ? "\"%s\" fills cells from 0 on, and the '\\0' is in cell %d. That is also the answer."
                                       : "\"%s\" ocupa as casas a partir de 0, e o '\\0' está na casa %d. Essa é também a resposta.",
             s, (int)in->v[0]);
}

/* --- grita ----------------------------------------------------------------------- */

static void grita_print(const MissionInput *in, int most, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    for (int i = 0; s[i] != 0 && i < most; i++) {
        s[i] = s[i] >= 'a' && s[i] <= 'z' ? (char)(s[i] - 'a' + 'A') : s[i];
    }
    snprintf(out, size, "[%s]\n", s);
}

OUTPUT(grita_copy) { grita_print(in, 0, out, size); }
OUTPUT(grita_first) { grita_print(in, 1, out, size); }

static const Slip grita_slips[] = {
    {grita_copy,
     {"Que linha escreve no texto, e não numa variável sua?", "Which line writes to the text, and not to a variable of yours?"},
     {"O texto saiu como entrou. char c = *s copia a letra, e mudar c não muda o texto. Escreva em *s.",
      "The text came out as it went in. char c = *s copies the letter, and changing c does not change the text. Write to *s."}},
    {grita_first,
     {"O que acontece com a segunda letra?", "What happens to the second letter?"},
     {"Só a primeira letra mudou. O laço precisa continuar, com s++, até o '\\0'.", "Only the first letter changed. The loop must go on, with s++, up to the '\\0'."}},
};

static void grita_explain(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    int small = 0;
    for (int i = 0; s[i] != 0; i++) {
        small += s[i] >= 'a' && s[i] <= 'z';
    }
    snprintf(out, size, tell_english() ? "In \"%s\", %d letter(s) are small and change. The other cells stay as they are."
                                       : "Em \"%s\", %d letra(s) são minúsculas e mudam. As outras casas ficam como estão.", s, small);
}

/* --- depois ---------------------------------------------------------------------- */

static void depois_print(const char *at, char *out, size_t size)
{
    if (at == NULL) {
        snprintf(out, size, "nada\n");
    } else {
        snprintf(out, size, "[%s]\n", at);
    }
}

OUTPUT(depois_at)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    depois_print(strchr(s, '@'), out, size);
}

OUTPUT(depois_stop) /* the starter: where the walk stops, whatever is there */
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    depois_print(s + strcspn(s, "@"), out, size);
}

OUTPUT(depois_last)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    const char *at = strrchr(s, '@');
    depois_print(at != NULL ? at + 1 : NULL, out, size);
}

OUTPUT(depois_empty)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    const char *at = strchr(s, '@');
    depois_print(at != NULL ? at + 1 : "", out, size);
}

static const Slip depois_slips[] = {
    {depois_stop,
     {"O laço para por dois motivos. Em qual deles c foi achado?", "The loop stops for two reasons. In which one was c found?"},
     {"São dois casos: se parou em c, a resposta é s + 1; se parou no '\\0', c não está no texto e a resposta é NULL.",
      "There are two cases: if it stopped at c, the answer is s + 1; if it stopped at the '\\0', c is not in the text and the answer is NULL."}},
    {depois_at,
     {"s parou em cima da '@' ou depois dela?", "Did s stop on the '@' or after it?"},
     {"A '@' veio junto. O endereço da letra seguinte é s + 1.", "The '@' came along. The address of the next letter is s + 1."}},
    {depois_last,
     {"Se há duas '@', em qual delas parar?", "If there are two '@', at which one do you stop?"},
     {"O programa seguiu até a última '@'. Devolva o endereço assim que achar a primeira.",
      "The program went on to the last '@'. Return the address as soon as you find the first."}},
    {depois_empty,
     {"Texto vazio e lugar nenhum são a mesma resposta?", "Are an empty text and nowhere the same answer?"},
     {"Sem '@' no texto, a resposta é NULL. O endereço do '\\0' é um texto vazio, que existe.",
      "With no '@' in the text, the answer is NULL. The address of the '\\0' is an empty text, which exists."}},
};

static void depois_explain(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    const char *at = strchr(s, '@');
    if (at == NULL) {
        snprintf(out, size, tell_english() ? "\"%s\" has no '@': the answer is NULL." : "\"%s\" não tem '@': a resposta é NULL.", s);
    } else {
        snprintf(out, size, tell_english() ? "In \"%s\", the first '@' is in cell %d. The answer is the address of cell %d."
                                           : "Em \"%s\", a primeira '@' está na casa %d. A resposta é o endereço da casa %d.",
                 s, (int)(at - s), (int)(at - s) + 1);
    }
}

/* --- nomes ----------------------------------------------------------------------- */

typedef bool (*Match)(const char *name, const char *wanted);
static bool same(const char *name, const char *wanted) { return strcmp(name, wanted) == 0; }
static bool same_start(const char *name, const char *wanted) { return strncmp(name, wanted, strlen(wanted)) == 0; }

static int found(const MissionInput *in, Match match, bool last, char *wanted)
{
    const int n = in->v[0];
    int at = -1;
    case_text(in, n + 1, wanted);
    for (int i = 0; i < n; i++) {
        if ((at < 0 || last) && match(case_name(in->v[1 + i]), wanted)) {
            at = i;
        }
    }
    return at;
}

OUTPUT(nomes_never)
{
    char wanted[MISSION_INPUTS];
    found(in, same, false, wanted);
    snprintf(out, size, "%s: -1\n", wanted);
}

OUTPUT(nomes_last)
{
    char wanted[MISSION_INPUTS];
    const int at = found(in, same, true, wanted);
    snprintf(out, size, "%s: %d\n", wanted, at);
}

OUTPUT(nomes_start)
{
    char wanted[MISSION_INPUTS];
    const int at = found(in, same_start, false, wanted);
    snprintf(out, size, "%s: %d\n", wanted, at);
}

static const Slip nomes_slips[] = {
    {nomes_never,
     {"Dois textos iguais moram no mesmo endereço?", "Do two equal texts live at the same address?"},
     {"Nada foi achado: == compara endereços, e alvo mora em outro lugar. Compare as letras, com strcmp.",
      "Nothing was found: == compares addresses, and alvo lives somewhere else. Compare the letters, with strcmp."}},
    {nomes_last,
     {"Se o nome aparece duas vezes, qual casa vale?", "If the name shows up twice, which cell counts?"},
     {"Saiu a última casa com o nome. Devolva i assim que achar o primeiro.", "The last cell with the name came out. Return i as soon as you find the first."}},
    {nomes_start,
     {"ra e rato são o mesmo nome?", "Are ra and rato the same name?"},
     {"Bastou o começo ser igual. Dois textos só são iguais se acabam na mesma casa também.",
      "An equal start was enough. Two texts are equal only if they also end in the same cell."}},
};

static void nomes_explain(const MissionInput *in, char *out, size_t size)
{
    char wanted[MISSION_INPUTS];
    const int at = found(in, same, false, wanted);
    snprintf(out, size, "%s", tell_english() ? "The list: " : "A lista: ");
    for (int i = 0; i < in->v[0]; i++) {
        tell_text(out, size, i > 0 ? ", " : "");
        tell_text(out, size, case_name(in->v[1 + i]));
    }
    tell_text(out, size, ". ");
    tell_text(out, size, wanted);
    if (at < 0) {
        tell_text(out, size, tell_english() ? " is not in it." : " não está nela.");
    } else {
        tell_int(out, size, tell_english() ? " is in cell " : " está na casa ", at);
        tell_text(out, size, ".");
    }
}

/* --- batismo ----------------------------------------------------------------------- */

OUTPUT(batismo_still)
{
    size_t used = 0;
    out[0] = 0;
    for (int k = 0; k < in->v[0]; k++) {
        used += (size_t)snprintf(out + used, size - used, "[rato]\n");
    }
}

static const Slip batismo_slips[] = {
    {batismo_still,
     {"nome = ... muda o ponteiro de quem?", "nome = ... changes whose pointer?"},
     {"O nome continua rato. nome é a sua cópia do endereço; o ponteiro de quem chamou é *nome.",
      "The name is still rato. nome is your copy of the address; the caller's pointer is *nome."}},
};

static void batismo_explain(const MissionInput *in, char *out, size_t size)
{
    if (in->v[0] == 0) {
        snprintf(out, size, "%s", tell_english() ? "No new name arrives: nothing is printed." : "Nenhum nome novo chega: nada é mostrado.");
        return;
    }
    char s[MISSION_INPUTS];
    case_text(in, 1, s);
    snprintf(out, size, tell_english() ? "The first new name is %s: %d letters and the '\\0', %d bytes in all."
                                       : "O primeiro nome novo é %s: %d letra(s) e o '\\0', %d bytes ao todo.",
             s, (int)in->v[1], (int)in->v[1] + 1);
}

/* --- chamada ------------------------------------------------------------------------ */

static void names_print(const int32_t *v, int n, char *out, size_t size)
{
    size_t used = 0;
    for (int i = 0; i < n; i++) {
        used += (size_t)snprintf(out + used, size - used, "%s ", case_name(v[i]));
    }
    snprintf(out + used, size - used, "\n");
}

/* Passes of a bubble sort over the numbers of the names. */
static void chamada_print(const MissionInput *in, int passes, int sign, char *out, size_t size)
{
    int32_t v[MISSION_INPUTS];
    const int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        v[i] = in->v[1 + i];
    }
    for (int k = 0; k < passes; k++) {
        for (int i = 0; i + 1 < n; i++) {
            if (sign * (v[i] - v[i + 1]) > 0) {
                const int32_t t = v[i];
                v[i] = v[i + 1];
                v[i + 1] = t;
            }
        }
    }
    names_print(v, n, out, size);
}

OUTPUT(chamada_still) { chamada_print(in, 0, 1, out, size); }
OUTPUT(chamada_once) { chamada_print(in, 1, 1, out, size); }
OUTPUT(chamada_backwards) { chamada_print(in, MISSION_INPUTS, -1, out, size); }

static const Slip chamada_slips[] = {
    {chamada_still,
     {"A troca mudou nomes[j] ou uma cópia de nomes[j]?", "Did the swap change nomes[j], or a copy of nomes[j]?"},
     {"A ordem não mudou: troca recebeu cópias de dois endereços. Ela precisa de &nomes[j], que é um char **.",
      "The order did not change: the swap got copies of two addresses. It needs &nomes[j], which is a char **."}},
    {chamada_once,
     {"Uma passada só basta para o menor chegar ao começo?", "Is a single pass enough for the smallest to reach the start?"},
     {"Os textos trocaram de casa uma vez só. Repita a passada n - 1 vezes.", "The texts changed cells only once. Repeat the pass n - 1 times."}},
    {chamada_backwards,
     {"strcmp(a, b) > 0 quer dizer que a vem antes ou depois?", "Does strcmp(a, b) > 0 mean that a comes before or after?"},
     {"Saiu de trás para frente. strcmp(a, b) > 0 diz que a vem depois de b: é aí que se troca.",
      "It came out backwards. strcmp(a, b) > 0 says that a comes after b: that is when to swap."}},
};

static void chamada_explain(const MissionInput *in, char *out, size_t size)
{
    int first = 1;
    for (int i = 2; i < in->count; i++) {
        first = in->v[i] < in->v[first] ? i : first;
    }
    snprintf(out, size, tell_english() ? "First in the dictionary is %s, which came in cell %d. Its address goes to cell 0."
                                       : "Primeiro no dicionário vem %s, que chegou na casa %d. O endereço dele vai para a casa 0.",
             case_name(in->v[first]), first - 1);
}

/* --- comando ------------------------------------------------------------------------- */

/* cut: spaces become ends. Every gap starts a word, even an empty one. */
static void comando_print(const MissionInput *in, bool cut, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    int starts[MISSION_INPUTS] = {0};
    int n = 1;
    for (int i = 0; s[i] != 0 && n < MISSION_INPUTS; i++) {
        if (s[i] == ' ') {
            starts[n++] = i + 1;
        }
    }
    int used = snprintf(out, size, "argc=%d\n", n);
    for (int i = 0; i < n; i++) {
        const char *word = s + starts[i];
        const int length = (int)(cut ? strcspn(word, " ") : strlen(word));
        used += snprintf(out + used, size - (size_t)used, "argv[%d]=%.*s\n", i, length, word);
    }
}

OUTPUT(comando_uncut) { comando_print(in, false, out, size); }
OUTPUT(comando_gaps) { comando_print(in, true, out, size); }

static const Slip comando_slips[] = {
    {comando_uncut,
     {"O printf começa em partes[0]. Onde ele para?", "printf starts at partes[0]. Where does it stop?"},
     {"Os começos estão certos, mas cada palavra leva o resto da linha. Escreva '\\0' no lugar do espaço.",
      "The starts are right, but each word carries the rest of the line. Write '\\0' where the space is."}},
    {comando_gaps,
     {"Dois espaços seguidos têm uma palavra no meio?", "Do two spaces in a row have a word between them?"},
     {"Cada espaço virou uma palavra, até vazia. Uma palavra só começa onde há uma letra.",
      "Every space made a word, even an empty one. A word starts only where there is a letter."}},
};

static void comando_explain(const MissionInput *in, char *out, size_t size)
{
    char s[MISSION_INPUTS];
    case_text(in, 0, s);
    const int start = (int)strspn(s, " ");
    if (s[start] == 0) {
        snprintf(out, size, "%s", tell_english() ? "There is no letter in the line: argc is 0." : "Não há letra na linha: argc é 0.");
        return;
    }
    const int length = (int)strcspn(s + start, " ");
    snprintf(out, size, tell_english() ? "In \"%s\", argv[0] is %.*s: it starts in cell %d and its '\\0' goes in cell %d."
                                       : "Em \"%s\", argv[0] é %.*s: começa na casa %d, e o '\\0' dela fica na casa %d.",
             s, length, s + start, start, start + length);
}

const Teaching text_teachings[TEXT_TEACHINGS] = {
    {"tamanho",
     {"\"rato\" ocupa 5 casas: quatro letras e um 0, escrito '\\0', que marca o fim. É assim que printf(\"%s\") sabe onde parar. O vetor pode ter mais casas: o que vem depois do '\\0' não é do texto.",
      "\"rato\" takes 5 cells: four letters and a 0, written '\\0', which marks the end. That is how printf(\"%s\") knows where to stop. The array may have more cells: what comes after the '\\0' is not part of the text."},
     {"O n conta as casas já passadas, e todas eram letras. Quando s[n] é '\\0', n é ao mesmo tempo o índice do fim e a quantidade de letras.",
      "n counts the cells already passed, and all were letters. When s[n] is '\\0', n is both the index of the end and the number of letters."},
     {"A biblioteca já tem esta função: strlen(s), de string.h. Ela percorre o texto toda vez; num laço, guarde a resposta.",
      "The library already has this function: strlen(s), from string.h. It walks the whole text every time; in a loop, keep the answer."},
     SLIPS(tamanho_slips), tamanho_explain, true},
    {"grita",
     {"char *s guarda o endereço de uma letra. *s é a letra, e s++ passa para a próxima: um char ocupa 1 byte. O texto acaba quando *s é '\\0'. As letras são números em ordem: 'a' + 1 é 'b'.",
      "char *s keeps the address of a letter. *s is the letter, and s++ goes to the next: a char takes 1 byte. The text ends when *s is '\\0'. Letters are numbers in order: 'a' + 1 is 'b'."},
     {"Você escreveu em *s, a casa do texto de quem chamou. E s++ andou só com a sua cópia do endereço: lá fora, o texto ainda começa na primeira letra.",
      "You wrote to *s, the cell of the caller's text. And s++ moved only your copy of the address: outside, the text still starts at the first letter."},
     {"Com índice: s[i], de 0 até o '\\0'. É o mesmo laço. Ou toupper, de ctype.h, fora da RatVM.",
      "With an index: s[i], from 0 up to the '\\0'. It is the same loop. Or toupper, from ctype.h, outside the RatVM."},
     SLIPS(grita_slips), grita_explain, true},
    {"depois",
     {"Um char * pode apontar para qualquer letra, não só para a primeira. Quem lê a partir dali vê um texto menor, sem copiar nada. E quando não há para onde apontar, a resposta é NULL.",
      "A char * may point at any letter, not only the first. Whoever reads from there sees a shorter text, with nothing copied. And when there is nowhere to point, the answer is NULL."},
     {"O endereço devolvido cai dentro do texto de quem chamou, que continua vivo depois do return. Por isso não foi preciso copiar nem pedir memória.",
      "The address returned falls inside the caller's text, which is still alive after the return. That is why there was no need to copy or to ask for memory."},
     {"strchr(s, c), de string.h, acha a primeira c ou devolve NULL. Depois é só somar 1, se não for NULL.",
      "strchr(s, c), from string.h, finds the first c or returns NULL. Then just add 1, if it is not NULL."},
     SLIPS(depois_slips), depois_explain, false},
    {"nomes",
     {"Um texto é um char *. Uma fila de textos é uma fila de char *, e o endereço da primeira casa é um char **. nomes[i] é um texto inteiro; nomes[i][0] é a primeira letra dele.",
      "A text is a char *. A row of texts is a row of char *, and the address of its first cell is a char **. nomes[i] is a whole text; nomes[i][0] is its first letter."},
     {"Você comparou o que está escrito, e não onde está escrito. Os dois textos moram em lugares diferentes e mesmo assim são iguais.",
      "You compared what is written, not where it is written. The two texts live in different places and are equal all the same."},
     {"Sem a biblioteca: um laço que anda nos dois textos enquanto as letras são iguais, e confere se os dois acabaram juntos.",
      "Without the library: a loop that walks both texts while the letters are equal, and checks that both ended together."},
     SLIPS(nomes_slips), nomes_explain, false},
    {"batismo",
     {"nome é o endereço do ponteiro de quem chamou, e por isso é char **. *nome é o texto antigo, que veio do malloc: devolva-o. O texto novo pede strlen(novo) + 1 bytes, porque o '\\0' também ocupa lugar.",
      "nome is the address of the caller's pointer, and so it is a char **. *nome is the old text, which came from malloc: give it back. The new text asks for strlen(novo) + 1 bytes, because the '\\0' takes room too."},
     {"Quem chamou continua com um ponteiro só, sempre para um bloco vivo. Cada malloc teve o seu free: o antigo aqui, o último na main.",
      "The caller still has a single pointer, always to a living block. Each malloc had its free: the old one here, the last one in main."},
     {"Pedir o bloco novo antes de soltar o antigo: se novo fosse o próprio *nome, a cópia ainda daria certo.",
      "Asking for the new block before letting the old one go: if novo were *nome itself, the copy would still work."},
     SLIPS(batismo_slips), batismo_explain, false},
    {"chamada",
     {"Uma função que troca dois int recebe int *. Uma que troca dois char * recebe char **. As letras nem se mexem: só os endereços mudam de casa, e isso custa o mesmo para textos curtos ou longos.",
      "A function that swaps two ints gets int *. One that swaps two char * gets char **. The letters do not move: only the addresses change cells, and that costs the same for short and long texts."},
     {"Com &nomes[j], a troca escreveu na casa da fila, e não na cópia. É a troca do ato 5, com um asterisco a mais em tudo.",
      "With &nomes[j], the swap wrote to the cell of the row, not to a copy. It is the swap of act 5, with one more star on everything."},
     {"Trocar direto no laço: char *t = nomes[j]; nomes[j] = nomes[j + 1]; nomes[j + 1] = t; Assim nenhuma função precisa do char ** da casa.",
      "Swapping right in the loop: char *t = nomes[j]; nomes[j] = nomes[j + 1]; nomes[j + 1] = t; Then no function needs the cell's char **."},
     SLIPS(chamada_slips), chamada_explain, false},
    {"comando",
     {"argv é uma fila de textos, e todos podem morar na mesma linha: partes[i] aponta para o começo da palavra, e um '\\0' no lugar do espaço marca o fim dela. Nada é copiado.",
      "argv is a row of texts, and all of them may live in the same line: partes[i] points at the start of the word, and a '\\0' where the space was marks its end. Nothing is copied."},
     {"Cada palavra tem um começo, que é um endereço em partes, e um fim, que é um '\\0' na linha. Por isso a mesma memória virou vários textos.",
      "Each word has a start, which is an address in partes, and an end, which is a '\\0' in the line. That is how the same memory became several texts."},
     {"Dois laços: um pula os espaços, o outro anda até o fim da palavra. A linha original se perde: se ainda for precisa, separe uma cópia.",
      "Two loops: one skips the spaces, the other walks to the end of the word. The original line is lost: if you still need it, split a copy."},
     SLIPS(comando_slips), comando_explain, true},
};
