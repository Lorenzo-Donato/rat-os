/* A deck of the RAT-FM: what each sixteenth of a bar plays. */
#include <string.h>

#include "core/radio.h"
#include "core/radio_parts.h"

/* --- Deck initialization & musical evolution --------------------------------- */

static RadioPhase radio_phase_for_bar(int bar, const TrackSpec *t)
{
    if (bar < t->intro_bars) return RADIO_PHASE_IMMERSION;
    if (bar < t->intro_bars + t->ascent_bars) return RADIO_PHASE_ASCENT;
    if (t->rest_len > 0 && bar >= t->rest_at && bar < t->rest_at + t->rest_len) return RADIO_PHASE_REST;
    if (bar >= t->info.bars_total - t->diss_bars) return RADIO_PHASE_DISSOLUTION;
    if (t->rest_len > 0 && bar >= t->rest_at + t->rest_len) return RADIO_PHASE_RETURN;
    return RADIO_PHASE_TRANCE;
}

void radio_deck_start(Deck *d, int track_id, int sample_rate, uint32_t seed, int start_bar)
{
    memset(d, 0, sizeof *d);
    d->active = true;
    d->track_id = (track_id >= 0 && track_id < RADIO_TRACK_COUNT) ? track_id : 0;
    const TrackSpec *t = &radio_tracks[d->track_id];
    d->bar = start_bar;
    d->step = -1; /* triggers bar 0 step 0 immediately on first sample */
    d->sample_pos = 0.0;
    d->step_len = (double)sample_rate * 60.0 / (double)t->info.bpm / 4.0;
    d->rng = seed | 1u;
    d->phase = radio_phase_for_bar(d->bar, t);
    d->bass.cur_freq = midi_hz(t->chords[0].root);
    d->bass.target_freq = d->bass.cur_freq;
}

/* Triggers Rhodes & Pad chords on chord changes / syncopated stabs. */
static void trigger_pad_chord(Deck *d, const TrackSpec *t, const Chord *c, float energy)
{
    static const float pans[MAX_VOICES] = {-0.55f, -0.22f, 0.22f, 0.55f, 0.0f};
    /* 4 upper jazz notes + 1 octave-up shimmer root */
    int notes[MAX_VOICES] = {c->notes[0], c->notes[1], c->notes[2], c->notes[3], c->root + 24};
    for (int i = 0; i < MAX_VOICES; i++) {
        ToneVoice *v = &d->pad[i];
        v->active = true;
        v->freq = midi_hz(notes[i]);
        v->target = (i == 4 ? 0.14f : 0.24f) * (0.75f + 0.25f * energy);
        v->attack = nz(t->pad_attack, 0.000045f); /* gentle swell */
        v->release = 0.000018f;
        v->pan = pans[i];
    }
}

static void trigger_rhodes_chord(Deck *d, const TrackSpec *t, const Chord *c, float vel, bool invert)
{
    static const float pans[4] = {-0.40f, -0.14f, 0.14f, 0.40f};
    for (int i = 0; i < 4; i++) {
        ToneVoice *v = &d->rhodes[i];
        int midi = c->notes[i] + (invert && i == 0 ? 12 : 0);
        v->active = true;
        v->freq = midi_hz(midi);
        v->env = 1.0f;
        v->vel = vel * t->rhodes_gain;
        v->pan = pans[i];
        v->age = 0;
        v->p1 = 0.0;
        v->p2 = 0.0;
    }
}

static void trigger_lead_note(Deck *d, int midi, float vel, float pan)
{
    ToneVoice *v = &d->lead;
    v->active = true;
    v->freq = midi_hz(midi);
    v->env = 1.0f;
    v->vel = vel;
    v->pan = pan;
    v->age = 0;
    v->p1 = 0.0;
    v->p2 = 0.0;
}

static void trigger_bass_note(Deck *d, int midi, float vel, int hold_samples)
{
    d->bass.target_freq = midi_hz(midi);
    d->bass.vel = vel;
    d->bass.hold = hold_samples;
    if (d->bass.env < 0.05f) {
        d->bass.cur_freq = d->bass.target_freq;
    }
}

/* --- Pattern helpers ---------------------------------------------------------- */

static inline float lvl_of(char c)
{
    switch (c) {
    case 'X': return 1.00f;
    case 'x': return 0.74f;
    case 'o': return 0.46f;
    case 'g': return 0.30f;
    default: return 0.0f;
    }
}

static inline char pat_at(const char *p, int idx)
{
    int n = p != NULL ? (int)strlen(p) : 0;
    return n > 0 ? p[idx % n] : '.';
}

/* What the parts of a step need to know about it. */
typedef struct {
    const TrackSpec *track;
    const Chord *chord;
    int bar;
    int step;
    int at;           /* the 16th in a pattern of two bars */
    int variation;    /* which of the two patterns plays */
    bool bar8_var;
    bool bar16_var;
    float drums;      /* how loud each part is in this phase */
    float bass;
    float rhodes;
} StepPlan;

/* Phase energy shaping: natural waves without jarring drops. */
static void shape_phase(StepPlan *s, RadioPhase phase, RadioMode mode)
{
    const TrackSpec *t = s->track;
    const int bar = s->bar;
    const int total = t->info.bars_total;
    s->drums = s->bass = s->rhodes = 1.0f;
    switch (phase) {
    case RADIO_PHASE_IMMERSION: {
        float k = clampf((float)(bar - t->drum_enter + 1) / 8.0f, 0.0f, 1.0f);
        s->drums = bar < t->drum_enter ? 0.0f : 0.45f * k;
        s->bass = (bar < t->bass_enter) ? 0.0f : 0.65f;
        s->rhodes = 0.85f;
        break;
    }
    case RADIO_PHASE_ASCENT:
        s->drums = 0.72f + 0.28f * clampf((float)(bar - t->intro_bars) / (float)(t->ascent_bars > 0 ? t->ascent_bars : 1), 0.0f, 1.0f);
        s->bass = 0.90f;
        s->rhodes = 0.95f;
        break;
    case RADIO_PHASE_TRANCE:
        s->drums = 1.0f;
        s->bass = 1.0f;
        s->rhodes = 0.90f;
        break;
    case RADIO_PHASE_REST:
        s->drums = nz(t->rest_drum, 0.32f);
        s->bass = (bar % 16 < 12) ? 0.25f : 0.65f;
        s->rhodes = 1.15f;
        break;
    case RADIO_PHASE_RETURN:
        s->drums = 1.05f;
        s->bass = 1.05f;
        s->rhodes = 1.00f;
        break;
    case RADIO_PHASE_DISSOLUTION:
        s->drums = clampf(1.0f - (float)(bar - (total - t->diss_bars)) / (float)(t->diss_bars > 0 ? t->diss_bars : 1), 0.15f, 1.0f);
        s->bass = 0.65f;
        s->rhodes = 0.90f;
        break;
    default: break;
    }

    if (mode == RADIO_MODE_JUNGLE && s->drums < 0.75f) {
        s->drums = 0.78f; /* keep the break rolling in Continuous Jungle mode */
        s->bass = s->bass < 0.8f ? 0.85f : s->bass;
    } else if (mode == RADIO_MODE_AMBIENT) {
        s->drums *= 0.28f;
        s->rhodes *= 1.12f;
    }
}

/* Suitcase Rhodes from the track's own comping pattern. */
static void step_rhodes(Deck *d, const StepPlan *s)
{
    const TrackSpec *t = s->track;
    float rl = lvl_of(pat_at(t->g.rhodes[s->variation], s->at));
    if (rl > 0.0f && !(s->step == 14 && d->phase == RADIO_PHASE_IMMERSION)) {
        if (t->rhodes_arp) {
            int n = d->arp_i++;
            int note = s->chord->notes[(n * 3 + s->bar) & 3] + ((n & 4) ? 12 : 0);
            ToneVoice *rv = &d->rhodes[n & 3];
            rv->active = true;
            rv->freq = midi_hz(note);
            rv->env = 1.0f;
            rv->vel = rl * 1.05f * s->rhodes * t->rhodes_gain;
            rv->pan = ((n & 1) ? 0.30f : -0.30f);
            rv->age = 0;
            rv->p1 = 0.0;
            rv->p2 = 0.0;
        } else {
            trigger_rhodes_chord(d, t, s->chord, rl * 0.95f * s->rhodes, s->bar16_var);
        }
    }
}

static bool step_phrase(Deck *d, const StepPlan *s)
{
    const TrackSpec *t = s->track;
    int bar = s->bar;
    int step = s->step;
    /* State the full phrase at the opening, then reprise it after the break.
     * The quieter improvisation below leaves the intervening bars open. */
    int reprise = t->rest_at + t->rest_len;
    if (bar < 2 || (bar >= reprise && bar < reprise + 2)) {
        int at = (bar < 2 ? bar : bar - reprise) * STEPS_PER_BAR + step;
        int note = t->phrase[at];
        if (note) {
            float velocity = (step % 4 == 0 ? 0.95f : 0.75f) * t->arp_gain;
            trigger_lead_note(d, note, velocity, at < STEPS_PER_BAR ? -0.20f : 0.20f);
        }
        return true;
    }
    return false;
}

/* Sparse RatOS leitmotif and telemetry chimes, delayed and reverberated. */
static void step_motif(Deck *d, const StepPlan *s)
{
    const TrackSpec *t = s->track;
    const int bar = s->bar;
    const int step = s->step;
    if (t->arp_gain > 0.0f && (d->phase == RADIO_PHASE_IMMERSION || d->phase == RADIO_PHASE_REST ||
                               d->phase == RADIO_PHASE_RETURN || (d->phase == RADIO_PHASE_TRANCE && s->bar16_var))) {
        int every = t->motif_every > 0 ? t->motif_every : 4;
        int gs = bar * STEPS_PER_BAR + step;
        if ((gs % every) == 0 && ((bar % 2) == 0 || d->phase == RADIO_PHASE_RETURN)) {
            int m_idx = (gs / every) & 7;
            if (t->motif_mode == 1 && s->bar16_var) m_idx = 7 - m_idx;
            int note = t->motif[m_idx];
            int prob = t->motif_prob > 0 ? t->motif_prob : 78;
            if (note > 0 && ((int)(rng_next(&d->rng) % 100u) < prob)) {
                int shift = (bar % 16 == 12) ? 12 : 0;
                if (t->motif_mode == 2 && (m_idx & 3) == 3 && s->bar8_var) shift += 12;
                float pan = ((m_idx) % 2 == 0) ? -0.38f : 0.38f;
                trigger_lead_note(d, note + shift, t->arp_gain * 0.55f, pan);
            }
        }
    }
}

/* Deep bass from the track's own line, held until its next hit. */
static void step_bass(Deck *d, const StepPlan *s)
{
    const TrackSpec *t = s->track;
    if (s->bass > 0.05f) {
        const char *bp = t->g.bass[s->variation];
        char bc = pat_at(bp, s->at);
        if (bc >= '0' && bc <= '3') {
            int k = bc - '0';
            int gap = 1;
            while (gap < 16 && pat_at(bp, s->at + gap) == '.') gap++;
            float vel = (k == 0 ? 0.92f : 0.70f);
            int hold = (int)(d->step_len * (gap * 0.92 > 1.5 ? gap * 0.92 : 1.5));
            trigger_bass_note(d, s->chord->root + t->bass_off[k], vel * s->bass, hold);
        }
    }
}

/* How the drums of a step are struck. */
typedef struct {
    float gain;
    float jitter;
    float bright;
    float bright_hat;
    float kick_pitch;
    float snare_pitch;
} Touch;

/* The kit's own patterns: kick, snare, ghost notes and closed hat. */
static void step_kit(Deck *d, const StepPlan *s, const Touch *k, int sr, bool breakdown)
{
    const Groove *g = &s->track->g;
    float kl = lvl_of(pat_at(g->kick[s->variation], s->at));
    if (kl > 0.0f && !breakdown) {
        radio_drum_trigger(&d->drums[DRUM_KICK], sr, DRUM_KICK, kl * 0.96f * k->gain * k->jitter, k->kick_pitch, 0.0f, k->bright);
    }
    float sl = lvl_of(pat_at(g->snare[s->variation], s->at));
    if (sl > 0.0f && !breakdown) {
        radio_drum_trigger(&d->drums[DRUM_SNARE], sr, DRUM_SNARE, sl * 0.88f * k->gain * k->jitter, k->snare_pitch, 0.0f, k->bright);
    } else if (sl > 0.0f && breakdown && sl >= 0.7f) {
        radio_drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, 0.40f * k->gain, 1.0f, 0.25f, k->bright);
    }
    float gl = lvl_of(pat_at(g->ghost[s->variation], s->at));
    if (gl > 0.0f) {
        float gpitch = (1.06f + 0.06f * rng_unit(&d->rng)) * k->snare_pitch;
        radio_drum_trigger(&d->drums[DRUM_GHOST], sr, DRUM_GHOST, gl * 1.25f * k->gain * k->jitter, gpitch,
                     (s->step & 1) ? 0.16f : -0.16f, k->bright);
    }
    float hl = lvl_of(pat_at(g->hat[s->variation], s->at));
    if (hl > 0.0f) {
        radio_drum_trigger(&d->drums[DRUM_HAT_C], sr, DRUM_HAT_C, hl * 0.62f * k->gain * k->jitter, 1.0f, 0.22f, k->bright_hat);
    }
}

/* Rims, shakers, rides and open hats. */
static void step_percussion(Deck *d, const StepPlan *s, const Touch *k, int sr)
{
    const TrackSpec *t = s->track;
    switch (pat_at(t->g.perc[s->variation], s->at)) {
    case 'r':
        radio_drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, 0.42f * k->gain, 1.0f, -0.30f, k->bright);
        break;
    case 't':
        radio_drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, 0.34f * k->gain, 1.18f, 0.30f, k->bright);
        break;
    case 's':
        radio_drum_trigger(&d->drums[DRUM_SHAKER], sr, DRUM_SHAKER, 0.34f * k->gain * k->jitter, 1.0f, -0.26f, k->bright_hat);
        break;
    case 'R':
        if (d->phase != RADIO_PHASE_IMMERSION && (!t->ride_return || d->phase == RADIO_PHASE_RETURN ||
                                                   d->phase == RADIO_PHASE_TRANCE)) {
            radio_drum_trigger(&d->drums[DRUM_RIDE], sr, DRUM_RIDE, 0.40f * k->gain * k->jitter, 1.0f, -0.32f, k->bright_hat);
        }
        break;
    case 'O':
        radio_drum_trigger(&d->drums[DRUM_HAT_O], sr, DRUM_HAT_O, 0.38f * k->gain, 1.0f, 0.28f, k->bright_hat);
        break;
    default: break;
    }
}

/* The fill that closes every fourth bar. */
static void step_fill(Deck *d, const StepPlan *s, const Touch *k, int sr)
{
    switch (pat_at(s->track->g.fill, s->step)) {
    case 'k': radio_drum_trigger(&d->drums[DRUM_KICK], sr, DRUM_KICK, 0.70f * k->gain, k->kick_pitch, 0.0f, k->bright); break;
    case 's': radio_drum_trigger(&d->drums[DRUM_SNARE], sr, DRUM_SNARE, 0.62f * k->gain, k->snare_pitch * 1.03f, 0.0f, k->bright); break;
    case 'g': radio_drum_trigger(&d->drums[DRUM_GHOST], sr, DRUM_GHOST, 0.42f * k->gain, 1.12f * k->snare_pitch, -0.10f, k->bright); break;
    case 'r': radio_drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, 0.50f * k->gain, 1.0f, 0.25f, k->bright); break;
    case 'h': radio_drum_trigger(&d->drums[DRUM_HAT_O], sr, DRUM_HAT_O, 0.38f * k->gain, 1.0f, 0.28f, k->bright_hat); break;
    case 'c': radio_drum_trigger(&d->drums[DRUM_RIDE], sr, DRUM_RIDE, 0.45f * k->gain, 1.0f, -0.3f, k->bright_hat); break;
    default: break;
    }
}

/* The drum engine, driven by the track's patterns. */
static void step_drums(Deck *d, const StepPlan *s, int sr, float energy, RadioMode mode)
{
    if (s->drums <= 0.05f) return;
    const TrackSpec *t = s->track;
    const float bright = (mode == RADIO_MODE_FOCUS) ? 0.78f : 0.96f;
    const bool breakdown = (d->phase == RADIO_PHASE_REST);
    const Touch touch = {
        .gain = s->drums * (0.78f + 0.28f * energy),
        .jitter = 0.90f + 0.18f * (0.5f + 0.5f * rng_unit(&d->rng)),
        .bright = bright,
        .bright_hat = bright * nz(t->hat_bright, 1.0f),
        .kick_pitch = nz(t->kick_pitch, 1.0f),
        .snare_pitch = nz(t->snare_pitch, 1.0f),
    };
    step_kit(d, s, &touch, sr, breakdown);
    step_percussion(d, s, &touch, sr);
    if ((s->bar % 4) == 3 && !breakdown) step_fill(d, s, &touch, sr);
}

/* Multi-timescale pattern sequencer triggered each 16th. Every track brings
 * its own groove, form, progression B and motif behaviour. */
void radio_deck_step(Deck *d, int sr, float energy, RadioMode mode)
{
    const TrackSpec *t = &radio_tracks[d->track_id];
    const int bar = d->bar;
    const int step = d->step;
    d->phase = radio_phase_for_bar(bar, t);

    const int cb = t->chord_bars > 0 ? t->chord_bars : 2;
    const bool use_b = t->chord_b_count > 0 &&
                       (d->phase == RADIO_PHASE_REST ||
                        (d->phase == RADIO_PHASE_RETURN && ((bar - t->rest_at) / (cb * t->chord_b_count)) % 2 == 1));
    StepPlan s = {
        .track = t,
        .chord = use_b ? &t->chords_b[(bar / cb) % t->chord_b_count] : &t->chords[(bar / cb) % t->chord_count],
        .bar = bar,
        .step = step,
        .at = (bar % 2) * STEPS_PER_BAR + step,
        .variation = (bar % 8) >= 4 ? 1 : 0,
        .bar8_var = (bar % 8) >= 4,
        .bar16_var = (bar % 16) >= 8,
    };
    shape_phase(&s, d->phase, mode);
    if (bar % cb == 0 && step == 0) { /* a lush pad on every chord change */
        trigger_pad_chord(d, t, s.chord, energy);
    }
    step_rhodes(d, &s);
    if (!step_phrase(d, &s)) step_motif(d, &s);
    step_bass(d, &s);
    step_drums(d, &s, sr, energy, mode);
}
