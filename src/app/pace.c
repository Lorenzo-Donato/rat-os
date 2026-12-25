#include "app/pace.h"

#include <stdio.h>
#include <string.h>

#include "app/script.h"
#include "core/files.h"
#include "raylib.h"

#define SLOWEST 8

typedef struct {
    int number;
    int scene;
    double seconds;
    double part[PACE_PARTS];
    FileWork files;
    char line[60];   /* of the script */
} Frame;

/* What the frames that compile or step a program cost. */
typedef struct {
    int key;
    int count;
    double seconds;
} KeyCost;

static struct {
    bool on;
    double begin, mark;
    int frames;
    double total;
    Frame now;
    Frame slowest[SLOWEST];   /* from the slowest down */
    FileWork files;
    KeyCost build, step;
} pace;

void pace_start(bool on)
{
    memset(&pace, 0, sizeof pace);
    pace.on = on;
    pace.build.key = KEY_F5;
    pace.step.key = KEY_F7;
}

void pace_frame_begin(void)
{
    if (!pace.on) {
        return;
    }
    memset(&pace.now, 0, sizeof pace.now);
    pace.now.number = pace.frames;
    pace.files = file_work();
    pace.begin = pace.mark = GetTime();
}

static void count_key(KeyCost *cost, double seconds)
{
    if (IsKeyPressed(cost->key)) {
        cost->count++;
        cost->seconds += seconds;
    }
}

void pace_done(PacePart part)
{
    if (!pace.on) {
        return;
    }
    const double now = GetTime();
    pace.now.part[part] = now - pace.mark;
    pace.mark = now;
    if (part == PACE_UPDATE) {
        snprintf(pace.now.line, sizeof pace.now.line, "%s", script_line());
        count_key(&pace.build, pace.now.part[part]);
        count_key(&pace.step, pace.now.part[part]);
    }
}

static void rank(const Frame *frame)
{
    int at = SLOWEST;
    while (at > 0 && frame->seconds > pace.slowest[at - 1].seconds) {
        at--;
    }
    if (at < SLOWEST) {
        memmove(&pace.slowest[at + 1], &pace.slowest[at], (size_t)(SLOWEST - 1 - at) * sizeof *frame);
        pace.slowest[at] = *frame;
    }
}

void pace_frame_end(int scene)
{
    if (!pace.on) {
        return;
    }
    const FileWork files = file_work();
    pace.now.scene = scene;
    pace.now.seconds = GetTime() - pace.begin;
    pace.now.files.writes = files.writes - pace.files.writes;
    pace.now.files.seconds = files.seconds - pace.files.seconds;
    pace.total += pace.now.seconds;
    pace.frames++;
    rank(&pace.now);
}

static double mean_ms(double seconds, int count)
{
    return count > 0 ? seconds * 1000 / count : 0;
}

void pace_report(bool crt, bool audio, bool music)
{
    if (pace.frames == 0) {
        return;
    }
    printf("frames=%d mean_ms=%.3f max_ms=%.3f F5_updates=%d F5_ms=%.3f F7_updates=%d F7_ms=%.3f crt=%d audio=%d music=%d\n",
           pace.frames, mean_ms(pace.total, pace.frames), pace.slowest[0].seconds * 1000,
           pace.build.count, mean_ms(pace.build.seconds, pace.build.count),
           pace.step.count, mean_ms(pace.step.seconds, pace.step.count), crt, audio, music);
    const FileWork all = file_work();
    printf("saved_files=%d mean_ms=%.3f\n", all.writes, mean_ms(all.seconds, all.writes));
    for (int i = 0; i < SLOWEST && pace.slowest[i].seconds > 0; i++) {
        const Frame *f = &pace.slowest[i];
        printf("slow=%d frame=%d ms=%.1f update_ms=%.1f grid_ms=%.1f picture_ms=%.1f files=%d files_ms=%.1f scene=%d line=%s\n",
               i + 1, f->number, f->seconds * 1000, f->part[PACE_UPDATE] * 1000, f->part[PACE_GRID] * 1000,
               f->part[PACE_PICTURE] * 1000, f->files.writes, f->files.seconds * 1000, f->scene, f->line);
    }
}
