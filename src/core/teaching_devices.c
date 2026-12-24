/* Slips and texts of act 11 on interrupts and devices. */
#include <stdio.h>

#include "core/kernel_devices.h"
#include "core/teaching_parts.h"

/* --- entrada ------------------------------------------------------------------ */

OUTPUT(entrada_no_high) { device_entry(in, ENTRY_NO_HIGH, out, size); }
OUTPUT(entrada_twice) { device_entry(in, ENTRY_LOW_TWICE, out, size); }
OUTPUT(entrada_swapped) { device_entry(in, ENTRY_SWAPPED, out, size); }

static const Slip entrada_slips[] = {
    {entrada_no_high,
     {"Que endereço o processador remonta a partir de baixo e alto?", "Which address does the processor put back from baixo and alto?"},
     {"Sem a metade de cima, ele pula para um lugar abaixo de 64 KiB, onde não há rotina nenhuma. alto recebe rotina >> 16.",
      "Without the high half, it jumps somewhere below 64 KiB, where there is no routine. alto gets rotina >> 16."}},
    {entrada_twice,
     {"O que cabe num uint16_t quando você grava 32 bits nele?", "What fits in a uint16_t when you write 32 bits to it?"},
     {"Só os 16 bits de baixo cabem, então alto ficou igual a baixo. Desça a metade de cima antes: rotina >> 16.",
      "Only the low 16 bits fit, so alto ended up equal to baixo. Bring the high half down first: rotina >> 16."}},
    {entrada_swapped,
     {"Qual metade o processador lê primeiro?", "Which half does the processor read first?"},
     {"As metades trocaram de lugar: baixo é rotina & 0xFFFF, e alto é rotina >> 16.",
      "The halves traded places: baixo is rotina & 0xFFFF, and alto is rotina >> 16."}},
};

static void entrada_explain(const MissionInput *in, char *out, size_t size)
{
    unsigned address = (unsigned)in->v[0];
    snprintf(out, size, tell_english() ? "0x%08X: %04X on top, %04X below." : "0x%08X: %04X em cima, %04X embaixo.",
             address, address >> 16, address & 0xFFFF);
}

/* --- relogio ------------------------------------------------------------------ */

OUTPUT(relogio_seconds) { device_clock(in, CLOCK_SECONDS, out, size); }
OUTPUT(relogio_thin) { device_clock(in, CLOCK_THIN, out, size); }
OUTPUT(relogio_no_day) { device_clock(in, CLOCK_NO_DAY, out, size); }

static const Slip relogio_slips[] = {
    {relogio_seconds,
     {"E depois do primeiro minuto?", "And after the first minute?"},
     {"Só os segundos apareceram. Minutos são s / 60 % 60 e horas s / 3600 % 24, com ':' entre eles.",
      "Only the seconds showed. Minutes are s / 60 % 60 and hours s / 3600 % 24, with ':' between them."}},
    {relogio_thin,
     {"Quantas letras tem o número 7?", "How many letters does the number 7 have?"},
     {"O relógio é gravado sempre no mesmo lugar da tela. Com largura variável, sobraria uma letra antiga. Use dois algarismos: n / 10 e n % 10.",
      "The clock is always written to the same place on the screen. With a changing width, an old letter would be left. Use two digits: n / 10 and n % 10."}},
    {relogio_no_day,
     {"Que horas são 25 horas depois da meia-noite?", "What time is it 25 hours after midnight?"},
     {"As horas passaram de 23. O resto por 24 as traz de volta: s / 3600 % 24.",
      "The hours went past 23. The remainder by 24 brings them back: s / 3600 % 24."}},
};

static void relogio_explain(const MissionInput *in, char *out, size_t size)
{
    int s = (int)in->v[0] / CLOCK_TICKS;
    snprintf(out, size, tell_english() ? "%d ticks are %d seconds: %d h, %d min and %d s."
                                       : "%d batidas são %d segundos: %d h, %d min e %d s.",
             (int)in->v[0], s, s / 3600, s / 60 % 60, s % 60);
}

/* --- tecla -------------------------------------------------------------------- */

OUTPUT(tecla_plain) { device_keys(in, (KeyHabit){.once = true}, out, size); }
OUTPUT(tecla_stuck) { device_keys(in, (KeyHabit){.shifts = true, .once = true}, out, size); }
OUTPUT(tecla_twice) { device_keys(in, (KeyHabit){.shifts = true, .lets_go = true}, out, size); }

static const Slip tecla_slips[] = {
    {tecla_plain,
     {"Quem lembra que o shift está apertado?", "Who remembers that shift is down?"},
     {"O shift é uma tecla como as outras: ele avisa ao apertar e ao soltar. Guarde isso em *shift, que continua valendo na próxima chamada.",
      "Shift is a key like the others: it tells when it goes down and up. Keep that in *shift, which still holds at the next call."}},
    {tecla_stuck,
     {"O que o teclado manda quando o shift é solto?", "What does the keyboard send when shift is released?"},
     {"O shift nunca mais soltou. Ao soltar vem o mesmo código com SOLTOU: olhe se é um shift antes de descartar as teclas soltas.",
      "Shift never came back up. On release the same code comes with SOLTOU: check for a shift before throwing releases away."}},
    {tecla_twice,
     {"Por que cada letra saiu duas vezes?", "Why did each letter come out twice?"},
     {"Cada tecla interrompe ao apertar e ao soltar. Se o bit SOLTOU está aceso, devolva 0.",
      "Each key interrupts when pressed and when released. If the bit SOLTOU is lit, return 0."}},
};

static void tecla_explain(const MissionInput *in, char *out, size_t size)
{
    int down = 0;
    for (int i = 1; i < in->count; i++) {
        down += (in->v[i] & KEY_RELEASED) == 0;
    }
    snprintf(out, size, tell_english() ? "%d codes: %d keys pressed, %d released." : "%d códigos: %d teclas apertadas, %d soltas.",
             in->count - 1, down, in->count - 1 - down);
}

const Teaching device_teachings[DEVICE_TEACHINGS] = {
    {"entrada",
     {"Até aqui o kernel só falava. Para ouvir, ele não precisa perguntar o tempo todo: o aparelho interrompe o processador, que larga o que fazia e procura numa tabela quem atende. Cada linha dela tem 8 bytes, numa ordem escolhida em 1985.",
      "Until now the kernel only talked. To listen, it does not need to ask all the time: the device interrupts the processor, which drops what it was doing and looks up in a table who answers. Each row takes 8 bytes, in an order chosen in 1985."},
     {"(alto << 16) | baixo devolve rotina, bit por bit: nada se perde na divisão. É um callback que quem chama é o processador.",
      "(alto << 16) | baixo gives rotina back, bit by bit: nothing is lost in the split. It is a callback, called by the processor itself."},
     {"Faça a conta sem &: gravar rotina num uint16_t já guarda só os 16 bits de baixo. O & deixa a intenção escrita.",
      "Do it without &: writing rotina to a uint16_t already keeps only the low 16 bits. The & leaves the intent in writing."},
     SLIPS(entrada_slips), entrada_explain, false},
    {"relogio",
     {"O kernel não sabe que horas são. Ele tem um cristal que interrompe num ritmo certo, e uma conta. Todo o resto, do relógio ao escalonador, sai de contar batidas.",
      "The kernel does not know what time it is. It has a crystal that interrupts at a steady pace, and a count. Everything else, from the clock to the scheduler, comes from counting ticks."},
     {"/ diz quantas unidades inteiras cabem, e % o que sobra para a unidade menor. Como cada parte fica abaixo de 100, dois algarismos sempre bastam.",
      "/ tells how many whole units fit, and % what is left for the smaller unit. As each part stays below 100, two digits are always enough."},
     {"Encha out de trás para frente, num laço que tira os segundos, depois os minutos, com n % 60 e n /= 60.",
      "Fill out from the end, in a loop that takes the seconds, then the minutes, with n % 60 and n /= 60."},
     SLIPS(relogio_slips), relogio_explain, true},
    {"tecla",
     {"O teclado não manda letras. Ele manda números de teclas, e quem decide que 30 é um 'a' é o sistema. Por isso o mesmo teclado serve a línguas diferentes: basta trocar a tabela.",
      "The keyboard does not send letters. It sends key numbers, and the system decides that 30 is an 'a'. That is why the same keyboard serves different languages: just change the table."},
     {"*shift sempre reflete o último aviso de um shift, e só ele muda entre chamadas. O índice só chega a TECLADO depois de conferido contra TECLAS.",
      "*shift always reflects the last notice from a shift, and only it changes between calls. The index only reaches TECLADO after being checked against TECLAS."},
     {"Use duas tabelas, uma sem shift e outra com, e escolha pela segunda. Assim o shift também muda os números e a pontuação. Digite kernel na mesa e veja a sua letra chegar.",
      "Use two tables, one without shift and one with, and pick by it. Then shift also changes digits and punctuation. Type kernel at the desk and see your letter arrive."},
     SLIPS(tecla_slips), tecla_explain, true},
};
