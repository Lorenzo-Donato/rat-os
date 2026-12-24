#include "rats.h"

#include "console.h"
#include "cpu.h"
#include "tasks.h"
#include "video.h"

enum { RATS = 3, LANE = 20, RAT = 8 };

/* @pt Desenha a pista inteira, para apagar o rato de antes. A tela rola */
/* @pt noutra tarefa: sem a trava, a troca poderia cair no meio disto. */
/* @en Draws the whole lane, to wipe the rat from before. The screen scrolls */
/* @en in another task: without the lock, the change could land in here. */
static void draw(int rat, int x)
{
    static const char shape[] = "~~(__^.>";
    char lane[LANE + 1];
    for (int i = 0; i < LANE; i++) {
        lane[i] = i >= x && i < x + RAT ? shape[i - x] : ' ';
    }
    lane[LANE] = 0;
    uint32_t before = cpu_lock();
    escreve(screen, rat * COLUNAS + COLUNAS - LANE, lane, AMBER);
    cpu_unlock(before);
}

/* @pt As três tarefas rodam esta função. x mora na pilha de cada uma, */
/* @pt então cada rato tem o seu. */
/* @en The three tasks run this function. x lives on the stack of each one, */
/* @en so each rat has its own. */
static void run(void)
{
    int rat = task_me();
    for (int x = 0;; x = (x + 1) % (LANE - RAT + 1)) {
        draw(rat, x);
        task_sleep((unsigned)rat * 7);
    }
}

void rats_start(void)
{
    for (int i = 0; i < RATS; i++) {
        int rat = task_new(run);
        if (rat > 0) {
            draw(rat, 0);
        }
    }
}
