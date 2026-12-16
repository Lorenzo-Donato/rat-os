#include "app/record.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FRAMES_PER_SECOND 60

typedef struct {
    FILE *video;
    char sound_path[512];
    short *samples;  /* every sound so far, mixed */
    size_t count;
    size_t room;
    unsigned rate;   /* of the first sound; they are all the same */
    size_t frames;
} Recorder;

static Recorder rec;

bool record_open(const char *path)
{
    snprintf(rec.sound_path, sizeof rec.sound_path, "%s.wav", path);
    rec.video = fopen(path, "wb");
    return rec.video != NULL;
}

bool record_on(void)
{
    return rec.video != NULL;
}

void record_frame(void)
{
    if (rec.video == NULL) {
        return;
    }
    Image shot = LoadImageFromScreen(); /* always RGBA, 8 bits each */
    size_t size = (size_t)shot.width * (size_t)shot.height * 4;
    if (fwrite(shot.data, 1, size, rec.video) != size) {
        fprintf(stderr, "RatOS: the recording stopped: could not write it\n");
        fclose(rec.video);
        rec.video = NULL;
    }
    UnloadImage(shot);
    rec.frames++;
}

/* Silence up to that many samples. */
static bool reach(size_t count)
{
    if (count > rec.room) {
        size_t room = count * 2;
        short *more = realloc(rec.samples, room * sizeof *more);
        if (more == NULL) {
            return false;
        }
        rec.samples = more;
        rec.room = room;
    }
    if (count > rec.count) {
        memset(rec.samples + rec.count, 0, (count - rec.count) * sizeof *rec.samples);
        rec.count = count;
    }
    return true;
}

void record_sound(const Wave *wave)
{
    if (rec.video == NULL || wave->data == NULL) {
        return;
    }
    rec.rate = wave->sampleRate;
    const short *from = wave->data;
    size_t at = rec.frames * rec.rate / FRAMES_PER_SECOND;
    if (!reach(at + wave->frameCount)) {
        return;
    }
    for (size_t i = 0; i < wave->frameCount; i++) {
        int sum = rec.samples[at + i] + from[i];
        rec.samples[at + i] = (short)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
    }
}

void record_close(void)
{
    if (rec.video != NULL) {
        fclose(rec.video);
        rec.video = NULL;
    }
    if (rec.count > 0 && reach(rec.frames * rec.rate / FRAMES_PER_SECOND)) {
        Wave all = {0};
        all.frameCount = (unsigned)rec.count;
        all.sampleRate = rec.rate;
        all.sampleSize = 16;
        all.channels = 1;
        all.data = rec.samples;
        ExportWave(all, rec.sound_path);
    }
    free(rec.samples);
    memset(&rec, 0, sizeof rec);
}
