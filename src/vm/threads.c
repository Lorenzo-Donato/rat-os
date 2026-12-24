#include "vm/threads.h"

#include <string.h>

#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/memory_parts.h"

enum { WHO = VM_MAX_THREADS + 1 }; /* 0 is main */

/* What each thread knows of the others: how far each one had gone the last
 * time a create, a join or a mutex put it before. */
typedef struct {
    uint32_t seen[WHO];
} Clock;

typedef enum { THREAD_WAITING, THREAD_RUNNING, THREAD_ENDED, THREAD_JOINED } ThreadState;

typedef struct {
    ThreadState state;
    int function;
    int32_t argument;
    int32_t result;
    int file, line, col;   /* of its thrd_create */
} Thread;

typedef struct {
    int owner;             /* -1 when open */
    int line;              /* of the lock */
    bool gone;
    Clock clock;           /* of whoever opened it last */
} Mutex;

/* The last uses of one byte: of the writes only one matters. */
typedef struct {
    uint32_t wrote;
    uint32_t read[WHO];
    uint16_t wrote_line, read_line[WHO];
    uint8_t writer;
} Use;

static Clock clocks[WHO];
static Thread threads[WHO];
static Mutex mutexes[VM_MAX_MUTEXES];
static int thread_count, mutex_count;
static int current;

static Use stack_uses[VM_STACK_SLOTS * 4];
static Use heap_uses[VM_HEAP_CELLS * 4];
static Use global_uses[VM_GLOBAL_CELLS * 4];
static Use *const areas[] = {[AREA_STACK] = stack_uses, [AREA_HEAP] = heap_uses, [AREA_GLOBALS] = global_uses};

bool thr_watching;

static const struct {
    const char *name;
    int argc;
} calls[THR_COUNT] = {
    [THR_CREATE] = {"thrd_create", 3},   [THR_JOIN] = {"thrd_join", 2},
    [THR_MTX_INIT] = {"mtx_init", 2},    [THR_MTX_LOCK] = {"mtx_lock", 1},
    [THR_MTX_UNLOCK] = {"mtx_unlock", 1}, [THR_MTX_DESTROY] = {"mtx_destroy", 1},
};

int thr_find(const char *name)
{
    for (int i = 0; i < THR_COUNT; i++) {
        if (strcmp(calls[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int thr_argc(int call)
{
    return calls[call].argc;
}

const char *thr_name(int call)
{
    return calls[call].name;
}

int thr_created(void)
{
    return thread_count;
}

void thr_reset(void)
{
    if (thr_watching) { /* most programs have no thread, and pay nothing */
        memset(stack_uses, 0, sizeof stack_uses);
        memset(heap_uses, 0, sizeof heap_uses);
        memset(global_uses, 0, sizeof global_uses);
    }
    thr_watching = false;
    memset(clocks, 0, sizeof clocks);
    for (int i = 0; i < WHO; i++) {
        clocks[i].seen[i] = 1;
    }
    thread_count = mutex_count = current = 0;
}

/* --- races -------------------------------------------------------------------- */

static RATOS_NORETURN void race(const char *name, int line, const Node *at)
{
    if (name[0] == 0) {
        mem_fault(FAULT_RACE, at, "corrida de dados num bloco do malloc: outra thread o usa na linha %d, e nada diz quem vem antes", line);
    }
    mem_fault(FAULT_RACE, at, "corrida de dados em '%s': outra thread usa a mesma memória na linha %d, e nada diz quem vem antes", name, line);
}

void thr_use(ThreadArea area, int byte, int bytes, bool writes, const char *name, const Node *at)
{
    const Clock *mine = &clocks[current];
    for (Use *u = areas[area] + byte; bytes > 0; bytes--, u++) {
        if (u->wrote > mine->seen[u->writer]) {
            race(name, u->wrote_line, at);
        }
        for (int t = 0; writes && t <= thread_count; t++) {
            if (u->read[t] > mine->seen[t]) {
                race(name, u->read_line[t], at);
            }
        }
        if (writes) {
            u->wrote = mine->seen[current];
            u->writer = (uint8_t)current;
            u->wrote_line = (uint16_t)at->line;
        } else {
            u->read[current] = mine->seen[current];
            u->read_line[current] = (uint16_t)at->line;
        }
    }
}

void thr_forget(ThreadArea area, int cell, int cells)
{
    memset(areas[area] + cell * 4, 0, sizeof(Use) * 4 * (size_t)cells);
}

/* What the other knew is now known here. */
static void learn(Clock *to, const Clock *from)
{
    for (int i = 0; i < WHO; i++) {
        to->seen[i] = from->seen[i] > to->seen[i] ? from->seen[i] : to->seen[i];
    }
}

/* --- threads ------------------------------------------------------------------ */

static int32_t create(int32_t out, int32_t function, int32_t argument, const Node *n)
{
    if (thread_count == VM_MAX_THREADS) {
        vm_fail_node(n, "threads demais: a RatVM cria até %d por execução", VM_MAX_THREADS);
    }
    const int id = thread_count + 1;
    mem_store(out, id, 4, n);
    thread_count = id;
    threads[id] = (Thread){THREAD_WAITING, function, argument, 0, n->file, n->line, n->col};
    learn(&clocks[id], &clocks[current]);
    clocks[current].seen[current]++; /* from here on, neither comes first */
    thr_watching = true;
    return 0;
}

static void run(Thread *t, int id, const Node *n)
{
    const int before = current;
    current = id;
    t->state = THREAD_RUNNING;
    t->result = vm_call_function(t->function, &t->argument, NULL, NULL, -1, n);
    t->state = THREAD_ENDED;
    current = before;
}

static int32_t join(int32_t id, int32_t out, const Node *n)
{
    if (id < 1 || id > thread_count) {
        vm_fail_node(n, "thrd_join: este thrd_t não veio de um thrd_create");
    }
    Thread *t = &threads[id];
    if (t->state == THREAD_JOINED) {
        vm_fail_node(n, "thrd_join duas vezes na mesma thread: a da linha %d já foi esperada", t->line);
    }
    if (t->state == THREAD_RUNNING) {
        vm_fail_node(n, "impasse (deadlock): esta thread espera por si mesma, ou por quem espera por ela");
    }
    run(t, id, n);
    t->state = THREAD_JOINED;
    learn(&clocks[current], &clocks[id]);
    if (out != 0) {
        mem_store(out, t->result, 4, n);
    }
    return 0;
}

void thr_finish(void)
{
    for (int i = 1; i <= thread_count; i++) {
        const Thread *t = &threads[i];
        if (t->state != THREAD_JOINED) {
            vm_fail_in(t->file, t->line, t->col,
                       "ninguém esperou esta thread com thrd_join: quando main retorna, o programa acaba, e ela pode nem ter começado");
        }
    }
}

/* --- mutexes ------------------------------------------------------------------- */

static int32_t init_mutex(int32_t at, int32_t kind, const Node *n)
{
    if (kind != 0) {
        vm_fail_node(n, "mtx_init: a RatVM só conhece mtx_plain");
    }
    if (mutex_count == VM_MAX_MUTEXES) {
        vm_fail_node(n, "mutexes demais: a RatVM cria até %d por execução", VM_MAX_MUTEXES);
    }
    mutexes[mutex_count] = (Mutex){.owner = -1};
    mem_store(at, ++mutex_count, 4, n);
    return 0;
}

static Mutex *mutex_at(int32_t at, const Node *n)
{
    const int32_t id = mem_load(at, 4, n);
    if (id < 1 || id > mutex_count || mutexes[id - 1].gone) {
        vm_fail_node(n, "este mutex não foi preparado: chame mtx_init antes de usar, e não use depois do mtx_destroy");
    }
    return &mutexes[id - 1];
}

static int32_t lock(Mutex *m, const Node *n)
{
    if (m->owner == current) {
        vm_fail_node(n, "impasse (deadlock): esta thread já trancou este mutex na linha %d, e agora espera por si mesma", m->line);
    }
    if (m->owner >= 0) { /* it waits for this thread, or ended without opening */
        vm_fail_node(n, "impasse (deadlock): quem trancou este mutex na linha %d nunca vai abrir. Faltou um mtx_unlock?", m->line);
    }
    m->owner = current;
    m->line = n->line;
    learn(&clocks[current], &m->clock);
    return 0;
}

static int32_t unlock(Mutex *m, const Node *n)
{
    if (m->owner != current) {
        vm_fail_node(n, "mtx_unlock sem mtx_lock: esta thread não tem este mutex");
    }
    m->owner = -1;
    m->clock = clocks[current];
    clocks[current].seen[current]++;
    return 0;
}

static int32_t destroy(Mutex *m, const Node *n)
{
    if (m->owner >= 0) {
        vm_fail_node(n, "mtx_destroy num mutex ainda trancado (na linha %d)", m->line);
    }
    m->gone = true;
    return 0;
}

int32_t thr_call(const Node *n)
{
    int32_t args[3] = {0};
    int argc = 0;
    for (int a = n->b; a >= 0; a = vm_node(a)->next) {
        args[argc++] = vm_eval(a);
    }
    vm_tick(n);
    switch ((ThreadCall)n->value) {
    case THR_CREATE: return create(args[0], vm_checked_function(args[1], n), args[2], n);
    case THR_JOIN: return join(args[0], args[1], n);
    case THR_MTX_INIT: return init_mutex(args[0], args[1], n);
    case THR_MTX_LOCK: return lock(mutex_at(args[0], n), n);
    case THR_MTX_UNLOCK: return unlock(mutex_at(args[0], n), n);
    case THR_MTX_DESTROY: return destroy(mutex_at(args[0], n), n);
    default: return 0;
    }
}
