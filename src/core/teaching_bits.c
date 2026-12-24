/* Slips and texts of the missions on bits. */
#include <stdio.h>

#include "core/teaching_lists.h"
#include "core/teaching_parts.h"

/* The lowest places of v, highest first: "0101". */
static void bits_text(unsigned v, int places, char *out)
{
    for (int i = 0; i < places; i++) {
        out[i] = (v >> (places - 1 - i) & 1u) ? '1' : '0';
    }
    out[places] = 0;
}

/* --- terminal ---------------------------------------------------------------- */

static void code_is(int v, char *out, size_t size) { snprintf(out, size, "Codigo: %d\n", v); }

/* The number, reading the row from its end or from its start. */
static int code_of(const MissionInput *in, bool lowest_first)
{
    int code = 0;
    for (int i = 1; i < in->count; i++) {
        code |= (int)in->v[i] << (lowest_first ? i - 1 : in->count - 1 - i);
    }
    return code;
}

OUTPUT(terminal_or) { code_is(count_above(in->v + 1, in->count - 1, 0) > 0, out, size); }
OUTPUT(terminal_count) { code_is(count_above(in->v + 1, in->count - 1, 0), out, size); }
OUTPUT(terminal_reversed) { code_is(code_of(in, true), out, size); }
OUTPUT(terminal_late) { code_is(code_of(in, false) * 2, out, size); }

static const Slip terminal_slips[] = {
    {terminal_or,
     {"Em que casa cada bit novo está entrando?",
      "Which place is each new bit going into?"},
     {"Todos entram na casa que vale 1, e o código nunca passa de 1. Antes de pôr o bit, empurre os que já estão lá: "
      "codigo << 1.",
      "They all go into the place worth 1, so the code never gets past 1. Before putting the bit in, push the ones "
      "already there: code << 1."}},
    {terminal_count,
     {"O programa conta os bits ou lhes dá um lugar?",
      "Does the program count the bits or give them a place?"},
     {"Saiu quantos bits 1 havia. Cada casa vale o dobro da seguinte, então a posição também conta.",
      "It printed how many bits were 1. Each place is worth twice the next one, so the position counts too."}},
    {terminal_reversed,
     {"O primeiro bit lido é o mais alto ou o mais baixo?",
      "Is the first bit read the highest or the lowest?"},
     {"O número saiu de trás para a frente. O primeiro bit é o mais alto: quem chega depois o empurra para a esquerda.",
      "The number came out backwards. The first bit is the highest: those that come later push it to the left."}},
    {terminal_late,
     {"O que acontece depois do último bit?",
      "What happens after the last bit?"},
     {"Saiu o dobro: o programa empurra depois de pôr o bit, e o último ainda anda uma casa. Empurre antes.",
      "It came out doubled: the program pushes after putting the bit in, and the last one still moves. Push before."}},
};

static void terminal_explain(const MissionInput *in, char *out, size_t size)
{
    int32_t steps[MISSION_INPUTS] = {0};
    const int n = in->count - 1;
    for (int i = 0; i < n; i++) {
        steps[i] = (i > 0 ? steps[i - 1] << 1 : 0) | in->v[i + 1];
    }
    snprintf(out, size, "%s", tell_english() ? "The bits are " : "Os bits são ");
    tell_values(out, size, in->v + 1, n);
    tell_text(out, size, tell_english() ? ". The code goes " : ". O código vai ");
    tell_values(out, size, steps, n);
    tell_int(out, size, tell_english() ? " and ends in " : " e acaba em ", (int)steps[n - 1]);
    tell_text(out, size, ".");
}

/* --- portas ------------------------------------------------------------------ */

OUTPUT(portas_any) { snprintf(out, size, "%s\n", (in->v[0] & in->v[1]) != 0 ? "aberta" : "fechada"); }
OUTPUT(portas_equal) { snprintf(out, size, "%s\n", in->v[0] == in->v[1] ? "aberta" : "fechada"); }
OUTPUT(portas_reversed) { snprintf(out, size, "%s\n", (in->v[0] & in->v[1]) == in->v[0] ? "aberta" : "fechada"); }

static const Slip portas_slips[] = {
    {portas_any,
     {"Uma porta pede 5, que é 4 + 1. Basta ter o 4?",
      "A door asks for 5, which is 4 + 1. Is having the 4 enough?"},
     {"O programa abre com uma permissão em comum. A porta quer todas: compare cracha & porta com a própria porta.",
      "The program opens with one permission in common. The door wants them all: compare cracha & porta with porta "
      "itself."}},
    {portas_equal,
     {"Quem tem permissões a mais deve ficar de fora?",
      "Should whoever has extra permissions stay out?"},
     {"Assim só abre um crachá idêntico à porta. As permissões a mais não atrapalham: a peneira & as descarta.",
      "This way only a badge identical to the door opens it. Extra permissions do no harm: the & sieve drops them."}},
    {portas_reversed,
     {"Quem precisa estar contido em quem?",
      "Which one must be inside the other?"},
     {"A comparação está trocada: o programa pede que a porta tenha tudo do crachá. É o crachá que precisa ter tudo da "
      "porta.",
      "The comparison is swapped: the program wants the door to have all of the badge. It is the badge that must have "
      "all of the door."}},
};

static void portas_explain(const MissionInput *in, char *out, size_t size)
{
    char badge[8], door[8], both[8];
    const unsigned c = (unsigned)in->v[0], p = (unsigned)in->v[1];
    bits_text(c, 5, badge);
    bits_text(p, 5, door);
    bits_text(c & p, 5, both);
    const bool en = tell_english();
    snprintf(out, size, en ? "Badge %s, door %s. Badge & door is %s: %s" : "Crachá %s, porta %s. Crachá & porta dá %s: %s", badge, door, both,
             (c & p) == p ? (en ? "all the door asks for." : "tudo o que a porta pede.") : (en ? "something is missing." : "falta alguma coisa."));
}

/* --- habilidades ------------------------------------------------------------- */

enum { BY_FLIPPING, BY_REPLACING, BY_SHOWING_THE_MASK, BY_EMPTYING };

/* The orders, each slip with its own way of getting one of them wrong. */
static void trades(const MissionInput *in, int slip, char *out, size_t size)
{
    int rat = 0;
    out[0] = 0;
    for (int k = 1; k + 1 < in->count; k += 2) {
        const int f = 1 << in->v[k + 1];
        if (in->v[k] == 1) {
            rat = slip == BY_REPLACING ? f : rat | f;
        } else if (in->v[k] == 2) {
            rat = slip == BY_FLIPPING ? rat ^ f : slip == BY_EMPTYING ? 0 : rat & ~f;
        } else if (in->v[k] == 3) {
            rat ^= f;
        } else {
            tell_int(out, size, "", slip == BY_SHOWING_THE_MASK ? rat & f : (rat & f) != 0);
            tell_text(out, size, " ");
        }
    }
    tell_int(out, size, "\nFlags: ", rat);
    tell_text(out, size, "\n");
}

OUTPUT(habilidades_flip) { trades(in, BY_FLIPPING, out, size); }
OUTPUT(habilidades_replace) { trades(in, BY_REPLACING, out, size); }
OUTPUT(habilidades_mask) { trades(in, BY_SHOWING_THE_MASK, out, size); }
OUTPUT(habilidades_empty) { trades(in, BY_EMPTYING, out, size); }

static const Slip habilidades_slips[] = {
    {habilidades_flip,
     {"O que ^= faz com um bit que já estava apagado?",
      "What does ^= do to a bit that was already out?"},
     {"^= inverte: tirar um ofício que o rato não tinha acabou por ensiná-lo. Para apagar sempre, rato &= ~f.",
      "^= flips: taking away a trade the rat did not have ended up teaching it. To always put it out, rat &= ~f."}},
    {habilidades_replace,
     {"Ao aprender um ofício, o rato esquece os outros?",
      "When it learns a trade, does the rat forget the others?"},
     {"rato = f joga fora o que já estava aceso. Com |= o bit novo entra e os antigos ficam.",
      "rat = f throws away what was already lit. With |= the new bit comes in and the old ones stay."}},
    {habilidades_mask,
     {"rato & f vale 1 ou vale f?",
      "Is rat & f worth 1, or worth f?"},
     {"A pergunta mostrou o valor do bit: 4, 8. Compare com zero, (rato & f) != 0, para ter 1 ou 0.",
      "The question printed the value of the bit: 4, 8. Compare it with zero, (rat & f) != 0, to get 1 or 0."}},
    {habilidades_empty,
     {"Tirar um ofício deve tirar todos?",
      "Should taking one trade away take them all?"},
     {"A ordem 2 zerou o rato inteiro. Apague só o bit pedido: rato &= ~f mantém os outros.",
      "Order 2 zeroed the whole rat. Put out only the bit asked for: rat &= ~f keeps the others."}},
};

static void habilidades_explain(const MissionInput *in, char *out, size_t size)
{
    char row[8];
    int rat = 0;
    snprintf(out, size, "%s", tell_english() ? "The flags after each order: 0000" : "As flags depois de cada ordem: 0000");
    for (int k = 1; k + 1 < in->count && k < 11; k += 2) {
        const int f = 1 << in->v[k + 1];
        rat = in->v[k] == 1 ? rat | f : in->v[k] == 2 ? rat & ~f : in->v[k] == 3 ? rat ^ f : rat;
        bits_text((unsigned)rat, 4, row);
        tell_text(out, size, ", ");
        tell_text(out, size, row);
    }
    tell_text(out, size, in->count > 11 ? ", ..." : ".");
}

/* --- frequencia -------------------------------------------------------------- */

typedef struct {
    int source_mask, channel_shift, channel_mask, strength_mask;
} Tuning;

static void tuned(const MissionInput *in, Tuning t, char *out, size_t size)
{
    out[0] = 0;
    for (int i = 1; i < in->count; i++) {
        const int s = (int)in->v[i];
        tell_int(out, size, "", s & t.source_mask);
        tell_int(out, size, " ", (s >> t.channel_shift) & t.channel_mask);
        tell_int(out, size, " ", (s >> 7) & t.strength_mask);
        tell_text(out, size, "\n");
    }
}

OUTPUT(frequencia_unshifted) { tuned(in, (Tuning){15, 0, 7 << 4, 127}, out, size); }
OUTPUT(frequencia_unmasked) { tuned(in, (Tuning){15, 4, ~0, 127}, out, size); }
OUTPUT(frequencia_noise) { tuned(in, (Tuning){15, 4, 7, ~0}, out, size); }
OUTPUT(frequencia_only_shifts) { tuned(in, (Tuning){~0, 4, ~0, ~0}, out, size); }

static const Slip frequencia_slips[] = {
    {frequencia_unshifted,
     {"O canal vai de 0 a 7. Por que saiu 48?",
      "The channel goes from 0 to 7. Why did 48 come out?"},
     {"A máscara achou os bits certos, mas eles continuam nas casas 4 a 6 e valem 16 vezes mais. Traga-os com >> 4.",
      "The mask found the right bits, but they are still in places 4 to 6 and worth 16 times more. Bring them down with "
      ">> 4."}},
    {frequencia_unmasked,
     {"O que ainda está acima do canal depois do >> 4?",
      "What is still above the channel after >> 4?"},
     {"O >> 4 trouxe o canal, e a força veio junto. Corte com & 7, que deixa só três bits.",
      "The >> 4 brought the channel down, and the strength came along. Cut it with & 7, which leaves only three bits."}},
    {frequencia_noise,
     {"Quem mora nos bits 14 e 15?",
      "Who lives in bits 14 and 15?"},
     {"Com ruído nos dois bits de cima, a força passa de 127. Ela tem 7 bits: & 127.",
      "With noise in the top two bits, the strength goes past 127. It has 7 bits: & 127."}},
    {frequencia_only_shifts,
     {"Onde o programa diz o tamanho de cada campo?",
      "Where does the program say how big each field is?"},
     {"Só há deslocamentos. O >> escolhe onde o campo começa; falta o & com a máscara, que diz onde ele acaba.",
      "There are only shifts. The >> chooses where the field starts; the & with a mask, which says where it ends, is "
      "missing."}},
};

static void frequencia_explain(const MissionInput *in, char *out, size_t size)
{
    char noise[4], strength[8], channel[4], source[8];
    const unsigned s = (unsigned)in->v[1];
    bits_text(s >> 14, 2, noise);
    bits_text(s >> 7, 7, strength);
    bits_text(s >> 4, 3, channel);
    bits_text(s, 4, source);
    snprintf(out, size,
             tell_english() ? "The first signal, %u, is %s %s %s %s. The strength is %u, the channel %u and the source %u."
                            : "O primeiro sinal, %u, é %s %s %s %s. A força é %u, o canal %u e a origem %u.",
             s, noise, strength, channel, source, s >> 7 & 127u, s >> 4 & 7u, s & 15u);
}

/* --- colonia ----------------------------------------------------------------- */

enum { WITHOUT_CLEARING, ONE_BIT_EACH, OVER_ALL };

static void packed(const MissionInput *in, int slip, char *out, size_t size)
{
    int32_t state[16];
    uint32_t map = 0;
    for (int k = 1; k + 1 < in->count; k += 2) {
        const int place = (int)in->v[k] * (slip == ONE_BIT_EACH ? 1 : 2);
        const uint32_t now = (uint32_t)in->v[k + 1] << place;
        map = slip == WITHOUT_CLEARING ? map | now : slip == OVER_ALL ? now : (map & ~(3u << place)) | now;
    }
    for (int r = 0; r < 16; r++) {
        state[r] = (int32_t)(map >> 2 * r & 3u);
    }
    tell_spaced(state, 16, out, size);
}

OUTPUT(colonia_mixed) { packed(in, WITHOUT_CLEARING, out, size); }
OUTPUT(colonia_close) { packed(in, ONE_BIT_EACH, out, size); }
OUTPUT(colonia_over) { packed(in, OVER_ALL, out, size); }

static const Slip colonia_slips[] = {
    {colonia_mixed,
     {"O rato andava (01) e passou a comer (10). Por que saiu 3?",
      "The rat was walking (01) and started eating (10). Why did 3 come out?"},
     {"O | só acende: 01 | 10 é 11. Apague os dois bits do rato com & ~(3u << casa) antes de escrever.",
      "The | only lights: 01 | 10 is 11. Put out the rat's two bits with & ~(3u << place) before writing."}},
    {colonia_close,
     {"Cada rato ocupa quantos bits?",
      "How many bits does each rat take?"},
     {"O programa anda uma casa por rato, e cada um escreve em cima do vizinho. O rato r começa no bit 2 * r.",
      "The program moves one place per rat, and each writes over its neighbor. Rat r starts at bit 2 * r."}},
    {colonia_over,
     {"E os outros quinze ratos?",
      "What about the other fifteen rats?"},
     {"Só o último ficou: *mapa = ... apaga a colônia inteira. Mexa apenas nos dois bits dele.",
      "Only the last one stayed: *mapa = ... wipes out the whole colony. Touch only its two bits."}},
};

static void colonia_explain(const MissionInput *in, char *out, size_t size)
{
    const int last = in->count - 2;
    const int rat = (int)in->v[last], state = (int)in->v[last + 1];
    char row[4];
    bits_text((unsigned)state, 2, row);
    snprintf(out, size, tell_english() ? "The last order puts rat %d in state %d. It lives in bits %d and %d, which end as %s, whatever they were."
                                       : "A última ordem põe o rato %d no estado %d. Ele mora nos bits %d e %d, que acabam em %s, seja lá como estavam.",
             rat, state, 2 * rat, 2 * rat + 1, row);
}

/* --- visitadas --------------------------------------------------------------- */

static void fresh_ones(const MissionInput *in, int cells, char *out, size_t size)
{
    bool seen[64] = {false};
    int fresh = 0;
    for (int k = 1; k < in->count; k++) {
        const int at = (int)in->v[k] % cells;
        fresh += !seen[at];
        seen[at] = true;
    }
    snprintf(out, size, "Novas: %d\n", fresh);
}

OUTPUT(visitadas_one_word) { fresh_ones(in, 32, out, size); }
OUTPUT(visitadas_forgets) { snprintf(out, size, "Novas: %d\n", (int)in->v[0]); }

static const Slip visitadas_slips[] = {
    {visitadas_one_word,
     {"As casas 3 e 35 caem no mesmo bit?",
      "Do cells 3 and 35 land on the same bit?"},
     {"As duas acendem o bit 3 de bits[0], e uma parece visita da outra. As casas de 32 em diante moram em bits[1]: use "
      "bits[casa / 32].",
      "Both light bit 3 of bits[0], and one looks like a visit to the other. Cells from 32 on live in bits[1]: use "
      "bits[casa / 32]."}},
    {visitadas_forgets,
     {"Alguém acende o bit depois da visita?",
      "Does anyone light the bit after the visit?"},
     {"Toda visita pareceu a primeira. Falta marcar: bits[casa / 32] |= m, antes do return 1.",
      "Every visit looked like the first. The mark is missing: bits[casa / 32] |= m, before the return 1."}},
};

static void visitadas_explain(const MissionInput *in, char *out, size_t size)
{
    const int last = (int)in->v[in->count - 1];
    snprintf(out, size, "%s", tell_english() ? "The cells: " : "As casas: ");
    tell_values(out, size, in->v + 1, in->count - 1);
    tell_int(out, size, tell_english() ? ". The last one, " : ". A última, ", last);
    tell_int(out, size, tell_english() ? ", is in bits[" : ", está em bits[", last / 32);
    tell_int(out, size, tell_english() ? "], at bit " : "], no bit ", last % 32);
    tell_text(out, size, ".");
}

/* --- the texts --------------------------------------------------------------- */

const Teaching bits_teachings[BITS_TEACHINGS] = {
    {"terminal",
     {"Um int é uma fila de bits, e cada casa vale o dobro da que está à direita: 8, 4, 2, 1. x << 1 empurra a fila "
      "inteira para a esquerda; x | y acende em x os bits acesos em y.",
      "An int is a row of bits, and each place is worth twice the one to its right: 8, 4, 2, 1. x << 1 pushes the whole "
      "row left; x | y lights in x the bits lit in y."},
     {"Depois de cada volta, codigo é o número escrito pelos bits lidos até ali. Empurrar abre a casa que vale 1, e o | "
      "põe nela o bit que chegou, sem mexer nas outras.",
      "After each turn, code is the number written by the bits read so far. Pushing opens the place worth 1, and | puts "
      "there the bit that came, touching no other."},
     {"codigo * 2 + bit dá o mesmo: empurrar uma casa é dobrar, e somar a uma casa vazia é acender. Com bits, o | diz "
      "melhor o que se quer.",
      "code * 2 + bit gives the same: pushing by one place is doubling, and adding to an empty place is lighting it. "
      "With bits, | says better what you mean."},
     SLIPS(terminal_slips), terminal_explain, true},
    {"portas",
     {"Vários sim ou não cabem num int só, um em cada bit. a & b é a peneira: deixa aceso só o que está aceso nos dois. "
      "O segundo número, que escolhe quais bits olhar, chama-se máscara.",
      "Several yes or no answers fit in a single int, one in each bit. a & b is the sieve: it keeps lit only what is lit "
      "in both. The second number, which chooses the bits to look at, is called a mask."},
     {"cracha & porta é o que o crachá tem do que a porta pede. Só é igual a porta quando nada faltou. Uma porta 0 não "
      "pede nada: 0 & x é 0, e ela abre para todos.",
      "cracha & porta is what the badge has of what the door asks. It equals porta only when nothing is missing. A door "
      "0 asks for nothing: 0 & x is 0, and it opens for all."},
     {"Procure o que falta: porta & ~cracha acende só as exigências que o crachá não tem. Se o resultado for 0, a porta "
      "abre.",
      "Look for what is missing: porta & ~cracha lights only the demands the badge does not meet. If the result is 0, "
      "the door opens."},
     SLIPS(portas_slips), portas_explain, false},
    {"habilidades",
     {"Uma flag é um bit com nome: 1 << 2 é a casa 2 acesa, sozinha. Quatro gestos bastam: | acende, & ~ apaga, ^ "
      "inverte, & pergunta. Cada um mexe só no bit da máscara e deixa os vizinhos como estavam.",
      "A flag is a bit with a name: 1 << 2 is place 2 lit, alone. Four gestures are enough: | lights, & ~ puts out, ^ "
      "flips, & asks. Each touches only the bit in the mask and leaves the neighbors as they were."},
     {"~f tem tudo aceso menos f. Com &, os outros bits passam e o de f vira 0, estivesse como estivesse. É por isso que "
      "repetir a ordem 2 não muda nada.",
      "~f has everything lit but f. With &, the other bits go through and the one in f becomes 0, whatever it was. That "
      "is why repeating order 2 changes nothing."},
     {"Um vetor int tem[4]; também guarda isso, com 16 bytes no lugar de um int. Com flags, copiar o rato ou comparar "
      "todos os ofícios é uma conta só.",
      "An array int has[4]; keeps this too, with 16 bytes instead of one int. With flags, copying the rat or comparing "
      "every trade is a single operation."},
     SLIPS(habilidades_slips), habilidades_explain, false},
    {"frequencia",
     {"Um protocolo guarda vários números num só, cada um com o seu trecho de bits, como as gavetas de um armário. Para "
      "ler um: >> até ele encostar na casa 0, e & com uma máscara do seu tamanho.",
      "A protocol keeps several numbers in one, each with its stretch of bits, like the drawers of a cabinet. To read "
      "one: >> until it touches place 0, and & with a mask of its size."},
     {"(1 << k) - 1 são k bits acesos: 7 é 111. O >> joga fora o que está abaixo do campo e o & apaga o que está acima. "
      "Sobra só ele, valendo o que vale.",
      "(1 << k) - 1 is k lit bits: 7 is 111. The >> throws away what is below the field and the & puts out what is above "
      "it. Only the field is left, worth what it is worth."},
     {"Com contas: sinal / 16 % 8. Dividir por 2^k é >> k e o resto por 2^k é a máscara, mas só enquanto o número não "
      "for negativo.",
      "With arithmetic: signal / 16 % 8. Dividing by 2^k is >> k and the remainder by 2^k is the mask, but only while "
      "the number is not negative."},
     SLIPS(frequencia_slips), frequencia_explain, false},
    {"colonia",
     {"Um int por rato gasta 32 bits para guardar um número de 0 a 3. Dois bits chegam: num unsigned moram 16 ratos. "
      "Para trocar um valor no meio dos outros, primeiro apague o lugar dele, depois acenda o novo.",
      "One int per rat spends 32 bits to keep a number from 0 to 3. Two bits are enough: 16 rats live in one unsigned. "
      "To change a value among the others, first put out its place, then light the new one."},
     {"3u << casa são os dois bits do rato; ~ os troca por todos os outros. O & apaga só o lugar dele e o | escreve num "
      "espaço vazio, então o estado antigo não se mistura.",
      "3u << place is the rat's two bits; ~ turns them into all the others. The & puts out only its place and the | "
      "writes into an empty space, so the old state does not mix in."},
     {"Inverta só o que mudou: *mapa ^= (*mapa >> casa & 3u ^ estado) << casa; Uma linha em vez de duas, e mais difícil "
      "de ler.",
      "Flip only what changed: *mapa ^= (*mapa >> place & 3u ^ estado) << place; One line instead of two, and harder to "
      "read."},
     SLIPS(colonia_slips), colonia_explain, false},
    {"visitadas",
     {"Um bitset é um vetor de sim ou não com um bit para cada um. O número da casa vira dois: em que unsigned ela está, "
      "casa / 32, e em que bit dele, casa % 32. É o mesmo que página e linha de um caderno.",
      "A bitset is an array of yes or no with one bit for each. The number of the cell becomes two: which unsigned it is "
      "in, casa / 32, and which bit of it, casa % 32. It is like the page and the line of a notebook."},
     {"Cada casa tem um bit só dela, porque a divisão e o resto juntos dizem o número exato. O bit fica aceso depois da "
      "primeira visita, e as seguintes o encontram assim.",
      "Each cell has a bit of its own, because the quotient and the remainder together tell the exact number. The bit "
      "stays lit after the first visit, and the next ones find it that way."},
     {"Com bits: casa >> 5 é casa / 32, e casa & 31 é casa % 32. O compilador já faz essa troca sozinho quando o número "
      "não é negativo.",
      "With bits: casa >> 5 is casa / 32, and casa & 31 is casa % 32. The compiler already makes this swap by itself "
      "when the number is not negative."},
     SLIPS(visitadas_slips), visitadas_explain, false},
};
