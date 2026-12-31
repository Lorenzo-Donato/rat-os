#ifndef _WIN32
#  define _GNU_SOURCE /* MAP_ANONYMOUS */
#endif
#include "memlab/os.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    void (*work)(int index);
    int index;
} Share;

#ifdef _WIN32

#include <windows.h>

#include <malloc.h>
#include <process.h>
#include <psapi.h>

double os_seconds(void)
{
    LARGE_INTEGER ticks;
    LARGE_INTEGER rate;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&rate);
    return (double)ticks.QuadPart / (double)rate.QuadPart;
}

size_t os_resident(void)
{
    PROCESS_MEMORY_COUNTERS m = {.cb = sizeof m};
    return GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m) ? m.WorkingSetSize : 0;
}

void *os_pages(size_t bytes)
{
    return VirtualAlloc(NULL, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
}

void os_give_back(void *pages, size_t bytes)
{
    (void)bytes;
    VirtualFree(pages, 0, MEM_RELEASE);
}

size_t os_usable(void *p)
{
    return _msize(p);
}

static unsigned __stdcall run(void *arg)
{
    const Share *s = arg;
    s->work(s->index);
    return 0;
}

bool os_together(void (*work)(int index), int n)
{
    HANDLE thread[OS_THREADS_MAX];
    Share share[OS_THREADS_MAX];
    int started = 0;
    while (started < n && started < OS_THREADS_MAX) {
        share[started] = (Share){work, started};
        thread[started] = (HANDLE)_beginthreadex(NULL, 0, run, &share[started], 0, NULL);
        if (thread[started] == NULL) {
            break;
        }
        started++;
    }
    for (int i = 0; i < started; i++) {
        WaitForSingleObject(thread[i], INFINITE);
        CloseHandle(thread[i]);
    }
    return started == n;
}

#else

#include <pthread.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#  include <malloc.h>
#elif defined(__APPLE__)
#  include <mach/mach.h>
#  include <malloc/malloc.h>
#endif

double os_seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

#ifdef __APPLE__
size_t os_resident(void)
{
    mach_task_basic_info_data_t info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    const kern_return_t got = task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &count);
    return got == KERN_SUCCESS ? (size_t)info.resident_size : 0;
}
#else
/* The second number of statm: resident pages. Only Linux has it. */
size_t os_resident(void)
{
    unsigned long pages = 0;
    FILE *f = fopen("/proc/self/statm", "r");
    if (f == NULL) {
        return 0;
    }
    if (fscanf(f, "%*u %lu", &pages) != 1) {
        pages = 0;
    }
    fclose(f);
    return (size_t)pages * (size_t)sysconf(_SC_PAGESIZE);
}
#endif

void *os_pages(size_t bytes)
{
    void *p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return p == MAP_FAILED ? NULL : p;
}

void os_give_back(void *pages, size_t bytes)
{
    munmap(pages, bytes);
}

size_t os_usable(void *p)
{
#ifdef __linux__
    return malloc_usable_size(p);
#elif defined(__APPLE__)
    return malloc_size(p);
#else
    (void)p;
    return 0;
#endif
}

static void *run(void *arg)
{
    const Share *s = arg;
    s->work(s->index);
    return NULL;
}

bool os_together(void (*work)(int index), int n)
{
    pthread_t thread[OS_THREADS_MAX];
    Share share[OS_THREADS_MAX];
    int started = 0;
    while (started < n && started < OS_THREADS_MAX) {
        share[started] = (Share){work, started};
        if (pthread_create(&thread[started], NULL, run, &share[started]) != 0) {
            break;
        }
        started++;
    }
    for (int i = 0; i < started; i++) {
        pthread_join(thread[i], NULL);
    }
    return started == n;
}

#endif
