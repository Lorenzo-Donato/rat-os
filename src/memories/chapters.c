#include <stdio.h>
#include <string.h>

#include "memories/exercises.h"

/* The numbers are those of the whole plan: the gaps are chapters to come. */
static const MemoryChapter chapters[MEMORIES_CHAPTERS] = {
    {4, "Memory for Rent", {"malloc: pedir memória", "malloc: asking for memory"},
     {"As gavetas da portaria. Quem chega diz quantos bytes quer e recebe uma chave, nunca uma promessa.",
      "The drawers at the front desk. Whoever arrives says how many bytes they want and gets a key, never a promise."},
     theory_rent, memories_rent, MEMORIES_RENT},
    {5, "Zero State", {"calloc: memória em zero", "calloc: memory at zero"},
     {"A sala lavada. Aqui os ratos apagam o que o inquilino anterior escreveu nas paredes.",
      "The washed room. Here the rats wipe what the previous tenant wrote on the walls."},
     theory_zero, memories_zero, MEMORIES_ZERO},
    {6, "Growing Pains", {"realloc: mudar de tamanho", "realloc: changing size"},
     {"O corredor das mudanças. Caixas passam de uma cela a outra, e cartas chegam ao endereço velho.",
      "The moving corridor. Boxes go from one cell to another, and mail reaches the old address."},
     theory_grow, memories_grow, MEMORIES_GROW},
    {7, "Letting Go", {"free: a vida de um bloco", "free: the life of a block"},
     {"O balcão de devoluções. Uma lembrança só descansa quando alguém devolve a chave.",
      "The returns counter. A memory only rests when someone hands back the key."},
     theory_letgo, memories_letgo, MEMORIES_LETGO},
    {8, "Ghost Bytes", {"Vazamentos, ponteiros pendentes e free duplo", "Leaks, dangling pointers and double free"},
     {"A ala assombrada. Celas sem dono, chaves de portas que já não existem.",
      "The haunted wing. Cells with no owner, keys to doors that are gone."},
     theory_ghosts, memories_ghosts, MEMORIES_GHOSTS},
    {9, "Broken Memories", {"Buffer overflow e uso depois do free", "Buffer overflow and use after free"},
     {"A parede rachada. O que transborda de uma cela estraga a lembrança do vizinho.",
      "The cracked wall. What spills from one cell ruins the neighbor's memory."},
     theory_broken, memories_broken, MEMORIES_BROKEN},
    {11, "The Arena", {"Arena Allocator: uma região, uma devolução", "Arena Allocator: one region, one release"},
     {"O salão aberto. Todos entram em fila, e ao apagar das luzes todos saem juntos.",
      "The open hall. Everyone enters in line, and when the lights go out everyone leaves together."},
     theory_arena, memories_arena, MEMORIES_ARENA},
};

const MemoryChapter *memories_chapter(int chapter)
{
    return &chapters[chapter < 0 || chapter >= MEMORIES_CHAPTERS ? 0 : chapter];
}

int memories_first(int chapter)
{
    int first = 0;
    for (int i = 0; i < chapter && i < MEMORIES_CHAPTERS; i++) {
        first += chapters[i].count;
    }
    return first;
}

int memories_chapter_of(int exercise)
{
    int chapter = MEMORIES_CHAPTERS - 1;
    while (chapter > 0 && exercise < memories_first(chapter)) {
        chapter--;
    }
    return chapter;
}

const MemoryExercise *memories_at(int exercise)
{
    const int i = exercise < 0 || exercise >= MEMORIES_EXERCISES ? 0 : exercise;
    const int chapter = memories_chapter_of(i);
    return &chapters[chapter].exercises[i - memories_first(chapter)];
}

int memories_find(const char *id)
{
    for (int i = 0; id != NULL && i < MEMORIES_EXERCISES; i++) {
        if (strcmp(memories_at(i)->mission.id, id) == 0) {
            return i;
        }
    }
    return -1;
}

const char *memories_starter(int exercise, Lang lang)
{
    return mission_starter(&memories_at(exercise)->mission, lang);
}

void memories_label(int exercise, char *out, size_t size)
{
    const int chapter = memories_chapter_of(exercise);
    snprintf(out, size, "%02d.%02d", chapters[chapter].number, exercise - memories_first(chapter) + 1);
}

void memories_file_name(int exercise, char *out, size_t size)
{
    snprintf(out, size, "%s.c", memories_at(exercise)->mission.id);
}
