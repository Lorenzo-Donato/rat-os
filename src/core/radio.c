#include "core/radio.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/radio_parts.h"

const char *radio_mode_name(RadioMode mode, Lang lang)
{
    static const char *const names[RADIO_MODE_COUNT][LANG_COUNT] = {
        [RADIO_MODE_ADAPTIVE] = {"Adaptativo", "Adaptive"},
        [RADIO_MODE_FOCUS]    = {"Concentração", "Focus"},
        [RADIO_MODE_AMBIENT]  = {"Ambient", "Ambient"},
        [RADIO_MODE_JUNGLE]   = {"Jungle contínuo", "Continuous Jungle"},
    };
    int m = (int)mode;
    if (m < 0 || m >= RADIO_MODE_COUNT) m = 0;
    return names[m][lang == LANG_EN ? LANG_EN : LANG_PT];
}

const char *radio_phase_name(RadioPhase phase)
{
    static const char *const names[RADIO_PHASE_COUNT] = {
        "Immersion", "Ascent", "Trance", "Rest", "Return", "Dissolution"
    };
    int p = (int)phase;
    return (p >= 0 && p < RADIO_PHASE_COUNT) ? names[p] : "Trance";
}

/* --- Public API -------------------------------------------------------------- */

RadioEngine *radio_create(int sample_rate, uint32_t seed)
{
    RadioEngine *r = calloc(1, sizeof *r);
    if (r == NULL) {
        return NULL;
    }
    r->sample_rate = sample_rate > 0 ? sample_rate : RADIO_RATE;
    radio_reset(r, seed);
    return r;
}

void radio_destroy(RadioEngine *r)
{
    free(r);
}

void radio_reset(RadioEngine *r, uint32_t seed)
{
    radio_reset_track(r, seed, 0);
}

void radio_reset_track(RadioEngine *r, uint32_t seed, int track)
{
    if (track < 0 || track >= RADIO_TRACK_COUNT) return;
    if (r == NULL) return;
    int sr = r->sample_rate;
    memset(r, 0, sizeof *r);
    r->sample_rate = sr;
    r->rng = seed | 1u;
    r->mode = RADIO_MODE_ADAPTIVE;
    r->ctx = RADIO_CTX_TITLE;
    r->pending_ctx = RADIO_CTX_TITLE;
    r->intensity = 1;
    r->sm_drum_gain = 1.0f;
    r->sm_drum_bright = 1.0f;
    r->sm_pad_open = 1.0f;
    r->sm_bass_gain = 1.0f;
    r->sm_fx_wet = 1.0f;
    r->lim_gain = 1.0f;
    radio_reverb_init(&r->reverb, sr);
    radio_refill_bag(r);

    radio_deck_start(&r->decks[0], track, sr, rng_next(&r->rng), 0);
    r->cur_deck = 0;
    r->change_serial = 1;
    r->tracks_played = 1;
    radio_record_history(r, track);
}

void radio_set_mode(RadioEngine *r, RadioMode mode)
{
    if (r == NULL) return;
    if ((int)mode < 0 || (int)mode >= RADIO_MODE_COUNT) return;
    r->mode = mode;
}

RadioMode radio_get_mode(const RadioEngine *r)
{
    return r != NULL ? r->mode : RADIO_MODE_ADAPTIVE;
}

void radio_set_context(RadioEngine *r, RadioContext ctx)
{
    if (r == NULL || (int)ctx < 0 || (int)ctx >= RADIO_CTX_COUNT) return;
    if (ctx != r->pending_ctx) {
        r->pending_ctx = ctx;
        r->ctx_hold_sec = 0.0f;
    }
}

RadioContext radio_get_context(const RadioEngine *r)
{
    return r != NULL ? r->ctx : RADIO_CTX_TITLE;
}

void radio_set_intensity(RadioEngine *r, int intensity)
{
    if (r == NULL) return;
    r->intensity = intensity < 0 ? 0 : intensity > 2 ? 2 : intensity;
}

int radio_get_intensity(const RadioEngine *r)
{
    return r != NULL ? r->intensity : 1;
}

void radio_next_track(RadioEngine *r)
{
    if (r == NULL) return;
    int next = radio_pick_next(r, false);
    radio_start_transition(r, next, 2.4f);
}

void radio_prev_track(RadioEngine *r)
{
    if (r == NULL) return;
    int cur = radio_current_track(r);
    int prev = (r->history_count > 1 && r->history[1] != cur)
                   ? r->history[1]
                   : (cur - 1 + RADIO_TRACK_COUNT) % RADIO_TRACK_COUNT;
    radio_start_transition(r, prev, 2.4f);
}

void radio_play_track(RadioEngine *r, int track_id, bool fast_fade)
{
    if (r == NULL || track_id < 0 || track_id >= RADIO_TRACK_COUNT) return;
    if (!r->transitioning && r->decks[r->cur_deck].track_id == track_id) return;
    radio_start_transition(r, track_id, fast_fade ? 2.2f : 8.5f);
}

int radio_current_track(const RadioEngine *r)
{
    if (r == NULL) return 0;
    int idx = r->transitioning ? (1 - r->cur_deck) : r->cur_deck;
    return r->decks[idx].track_id;
}

RadioPhase radio_current_phase(const RadioEngine *r)
{
    if (r == NULL) return RADIO_PHASE_IMMERSION;
    int idx = r->transitioning ? (1 - r->cur_deck) : r->cur_deck;
    return r->decks[idx].phase;
}

int radio_current_bar(const RadioEngine *r)
{
    if (r == NULL) return 0;
    int idx = r->transitioning ? (1 - r->cur_deck) : r->cur_deck;
    return r->decks[idx].bar;
}

bool radio_is_transitioning(const RadioEngine *r)
{
    return r != NULL && r->transitioning;
}

uint32_t radio_change_serial(const RadioEngine *r)
{
    return r != NULL ? r->change_serial : 0;
}

int radio_tracks_played(const RadioEngine *r)
{
    return r != NULL ? r->tracks_played : 0;
}

int radio_transitions_done(const RadioEngine *r)
{
    return r != NULL ? r->transitions_done : 0;
}

/* Target energy level for the active context & mode. */
static float target_energy(const RadioEngine *r)
{
    float e = 0.58f;
    switch (r->ctx) {
    case RADIO_CTX_BOOT:       e = 0.30f; break;
    case RADIO_CTX_TITLE:      e = 0.45f; break;
    case RADIO_CTX_DESK:       e = 0.50f; break;
    case RADIO_CTX_STUDIO:     e = 0.48f; break;
    case RADIO_CTX_STORY:      e = 0.62f; break;
    case RADIO_CTX_ARENA_PREP: e = 0.66f; break;
    case RADIO_CTX_ARENA:      e = 0.76f; break;
    case RADIO_CTX_BATTLE:     e = 0.86f; break;
    case RADIO_CTX_CRITICAL:   e = 0.94f; break;
    case RADIO_CTX_VICTORY:    e = 0.55f; break;
    case RADIO_CTX_DEFEAT:     e = 0.38f; break;
    default: break;
    }
    if (r->mode == RADIO_MODE_FOCUS) e = 0.48f;
    else if (r->mode == RADIO_MODE_AMBIENT) e = 0.30f;
    else if (r->mode == RADIO_MODE_JUNGLE) e = 0.82f;

    if (r->intensity == 0) e *= 0.72f;
    else if (r->intensity == 2) e = clampf(e * 1.15f, 0.25f, 1.0f);
    return e;
}

/* Context hysteresis: wait 1.5s before accepting a new gameplay context,
 * and respect switch_cooldown so music never thrashingly jumps. */
static void follow_context(RadioEngine *r, float block_sec)
{
    if (r->switch_cooldown > 0.0f) {
        r->switch_cooldown -= block_sec;
        if (r->switch_cooldown < 0.0f) r->switch_cooldown = 0.0f;
    }
    if (r->pending_ctx != r->ctx) {
        r->ctx_hold_sec += block_sec;
        float needed = (r->pending_ctx == RADIO_CTX_BOOT || r->pending_ctx == RADIO_CTX_VICTORY) ? 0.4f : 1.6f;
        if (r->ctx_hold_sec >= needed) {
            r->ctx = r->pending_ctx;
            /* Only auto-switch track on major context mismatch in Adaptive mode */
            if (r->mode == RADIO_MODE_ADAPTIVE && !r->transitioning && r->switch_cooldown <= 0.0f) {
                int cur_id = r->decks[r->cur_deck].track_id;
                bool matches = (radio_tracks[cur_id].info.ctx_mask & CTX_BIT(r->ctx)) != 0u;
                bool major = (r->ctx == RADIO_CTX_BATTLE || r->ctx == RADIO_CTX_VICTORY ||
                              r->ctx == RADIO_CTX_STUDIO || r->ctx == RADIO_CTX_BOOT);
                if (!matches && major) {
                    int next = radio_pick_next(r, true);
                    radio_start_transition(r, next, 6.5f);
                }
            }
        }
    }
}

/* Automatic radio cycling when the active track enters its final 8 bars. */
static void cycle_track(RadioEngine *r)
{
    if (r->transitioning) return;
    const Deck *ad = &r->decks[r->cur_deck];
    const TrackSpec *t = &radio_tracks[ad->track_id];
    if (ad->bar >= t->info.bars_total - 8 && (ad->bar % 4 == 0) && ad->step == 0) {
        int next = radio_pick_next(r, true);
        /* 8-bar DJ crossfade at track BPM */
        float bar_sec = 60.0f / (float)t->info.bpm * 4.0f;
        radio_start_transition(r, next, bar_sec * 8.0f);
    }
}

/* How loud each deck is in this sample, and how much of its bass is cut. */
typedef struct {
    float out;
    float in;
    float cut_out;
    float cut_in;
} Fade;

/* Moves the crossfade one sample on; at its end the decks trade places. */
static Fade advance_fade(RadioEngine *r, float sub_cut)
{
    Fade f = {.out = 1.0f};

    if (r->transitioning) {
        r->xfade += 1.0f / (r->xfade_dur * (float)r->sample_rate);
        if (r->xfade >= 1.0f) {
            r->xfade = 1.0f;
            r->decks[r->cur_deck].active = false;
            r->cur_deck = 1 - r->cur_deck;
            r->transitioning = false;
            r->transitions_done++;
        } else {
            /* Equal-power DJ crossfade curve */
            f.out = cosf(r->xfade * 0.5f * PI_F);
            f.in = sinf(r->xfade * 0.5f * PI_F);
            /* Sub-bass handoff at midpoint: prevents low-end mud/phase cancel */
            if (r->xfade < 0.5f) {
                f.cut_in = sub_cut;
                f.cut_out = 0.0f;
            } else {
                f.cut_in = 0.0f;
                f.cut_out = sub_cut;
            }
        }
    }
    return f;
}

/* The dry sound and what goes to the delay and the reverb. */
typedef struct {
    float dry_l, dry_r;
    float del_l, del_r;
    float rev_l, rev_r;
} Bus;

static void add_deck(RadioEngine *r, int deck, float gain, float sub_cut, Bus *bus)
{
    Bus b;
    radio_deck_sample(&r->decks[deck], r->sample_rate, r->sm_drum_gain, r->mode, r->sm_pad_open,
                      sub_cut, &b.dry_l, &b.dry_r, &b.del_l, &b.del_r, &b.rev_l, &b.rev_r);
    bus->dry_l += b.dry_l * gain;
    bus->dry_r += b.dry_r * gain;
    bus->del_l += b.del_l * gain;
    bus->del_r += b.del_r * gain;
    bus->rev_l += b.rev_l * gain;
    bus->rev_r += b.rev_r * gain;
}

/* Master conditioning: DC blocker, gentle high-frequency smoothing, tape saturation and a limiter. */
static void master(RadioEngine *r, float *left, float *right)
{
    float sr_f = (float)r->sample_rate;
    float dc_coeff = 2.0f * PI_F * 24.0f / sr_f;
    float air_coeff = clampf(2.0f * PI_F * 12800.0f / sr_f, 0.1f, 0.92f);

    *left -= onepole_lp(&r->dc_l, *left, dc_coeff);
    *right -= onepole_lp(&r->dc_r, *right, dc_coeff);
    *left = onepole_lp(&r->air_l, *left, air_coeff);
    *right = onepole_lp(&r->air_r, *right, air_coeff);

    /* Warm analog tape saturation & calibrated headroom (~ -16 LUFS, < -1.5 dBTP) */
    *left = tanhf(*left * 1.18f) * 0.68f;
    *right = tanhf(*right * 1.18f) * 0.68f;

    /* Smooth stereo-linked peak limiter at 0.78 (-2.1 dBFS -> safely < -1.2 dBTP) */
    float pk = fmaxf(fabsf(*left), fabsf(*right));
    const float ceiling = 0.78f;
    float need = pk > ceiling ? (ceiling / pk) : 1.0f;
    if (need < r->lim_gain) {
        r->lim_gain += (need - r->lim_gain) * 0.35f; /* fast attack */
    } else {
        r->lim_gain += (1.0f - r->lim_gain) * (18.0f / sr_f); /* smooth release */
    }
    *left = clampf(*left * r->lim_gain, -ceiling, ceiling);
    *right = clampf(*right * r->lim_gain, -ceiling, ceiling);
}

void radio_render_float(RadioEngine *r, float *out_stereo, int frames)
{
    if (r == NULL || out_stereo == NULL || frames <= 0) return;

    float sr_f = (float)r->sample_rate;
    float block_sec = (float)frames / sr_f;

    follow_context(r, block_sec);
    cycle_track(r);

    /* Tempo-synced stereo ping-pong delay taps (dotted 8th L, quarter R) */
    int main_id = radio_current_track(r);
    float beat_sec = 60.0f / (float)radio_tracks[main_id].info.bpm;
    int tap_l = (int)(beat_sec * 0.75f * sr_f);
    int tap_r = (int)(beat_sec * 1.00f * sr_f);
    if (tap_l >= DELAY_MAX - 8) tap_l = DELAY_MAX - 8;
    if (tap_r >= DELAY_MAX - 8) tap_r = DELAY_MAX - 8;

    float goal_e = target_energy(r);
    float goal_pad = 0.80f + 0.45f * goal_e;
    if (r->mode == RADIO_MODE_FOCUS) goal_pad = 0.88f;
    else if (r->mode == RADIO_MODE_AMBIENT) goal_pad = 1.08f;

    float sub_hpf_coeff = 2.0f * PI_F * 135.0f / sr_f; /* ~135 Hz sub-bass swap */

    for (int i = 0; i < frames; i++) {
        /* Smooth parameter ramps */
        r->sm_pad_open += (goal_pad - r->sm_pad_open) * (1.2f / sr_f);
        r->sm_drum_gain += (goal_e - r->sm_drum_gain) * (0.9f / sr_f);

        const Fade f = advance_fade(r, sub_hpf_coeff);
        Bus bus = {0};
        add_deck(r, r->cur_deck, f.out, f.cut_out, &bus);
        if (r->transitioning) add_deck(r, 1 - r->cur_deck, f.in, f.cut_in, &bus);

        /* Shared Master Stereo Delay & Reverb (preserves tails across transitions!) */
        float dl_out_l, dl_out_r, rv_out_l, rv_out_r;
        radio_delay_process(&r->delay, bus.del_l, bus.del_r, tap_l, tap_r, &dl_out_l, &dl_out_r);
        radio_reverb_process(&r->reverb, bus.rev_l + dl_out_l * 0.25f, bus.rev_r + dl_out_r * 0.25f,
                       &rv_out_l, &rv_out_r);

        float wet_scale = (r->mode == RADIO_MODE_AMBIENT) ? 0.56f : 0.42f;
        float ml = bus.dry_l + dl_out_l * 0.30f + rv_out_l * wet_scale;
        float mr = bus.dry_r + dl_out_r * 0.30f + rv_out_r * wet_scale;

        master(r, &ml, &mr);

        out_stereo[i * 2] = ml;
        out_stereo[i * 2 + 1] = mr;
    }
}

void radio_render(RadioEngine *r, int16_t *out_stereo, int frames)
{
    if (r == NULL || out_stereo == NULL || frames <= 0) return;
    float tmp[512 * 2];
    int done = 0;
    while (done < frames) {
        int chunk = frames - done;
        if (chunk > 512) chunk = 512;
        radio_render_float(r, tmp, chunk);
        for (int i = 0; i < chunk * 2; i++) {
            float v = tmp[i] * 32767.0f;
            out_stereo[(done * 2) + i] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
        }
        done += chunk;
    }
}
