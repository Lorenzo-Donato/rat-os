/* Which song the RAT-FM plays next. */
#include "core/radio.h"
#include "core/radio_parts.h"

/* --- Shuffle bag & contextual track selection -------------------------------- */

void radio_refill_bag(RadioEngine *r)
{
    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        r->bag[i] = i;
    }
    for (int i = RADIO_TRACK_COUNT - 1; i > 0; i--) {
        int j = (int)(rng_next(&r->rng) % (uint32_t)(i + 1));
        int tmp = r->bag[i];
        r->bag[i] = r->bag[j];
        r->bag[j] = tmp;
    }
    r->bag_pos = 0;
}

static bool in_recent_history(const RadioEngine *r, int track_id, int window)
{
    int lim = r->history_count < window ? r->history_count : window;
    for (int i = 0; i < lim; i++) {
        if (r->history[i] == track_id) return true;
    }
    return false;
}

void radio_record_history(RadioEngine *r, int track_id)
{
    for (int i = RADIO_HISTORY_LEN - 1; i > 0; i--) {
        r->history[i] = r->history[i - 1];
    }
    r->history[0] = track_id;
    if (r->history_count < RADIO_HISTORY_LEN) {
        r->history_count++;
    }
}

int radio_pick_next(RadioEngine *r, bool prefer_context)
{
    int current = r->decks[r->cur_deck].track_id;
    unsigned ctx_bit = CTX_BIT(r->ctx);

    /* Score all tracks: strongly avoid recent history, gently favor current context */
    int best_id = -1;
    float best_score = -1e9f;

    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        int id = r->bag[(r->bag_pos + i) % RADIO_TRACK_COUNT];
        if (id == current) continue;
        float score = (float)(rng_next(&r->rng) % 1000u) * 0.001f; /* 0..1 */
        if (in_recent_history(r, id, 4)) score -= 3.0f;
        else if (in_recent_history(r, id, 6)) score -= 1.2f;

        const TrackSpec *t = &radio_tracks[id];
        if (prefer_context && r->mode == RADIO_MODE_ADAPTIVE) {
            if ((t->info.ctx_mask & ctx_bit) != 0u) score += 2.2f;
        } else if (r->mode == RADIO_MODE_FOCUS) {
            if (t->info.energy <= 0.60f) score += 1.6f;
        } else if (r->mode == RADIO_MODE_AMBIENT) {
            if (t->info.energy <= 0.55f) score += 1.8f;
        } else if (r->mode == RADIO_MODE_JUNGLE) {
            if (t->info.energy >= 0.55f) score += 1.5f;
        }

        if (score > best_score) {
            best_score = score;
            best_id = id;
        }
    }

    r->bag_pos++;
    if (r->bag_pos >= RADIO_TRACK_COUNT) {
        radio_refill_bag(r);
    }
    return best_id >= 0 ? best_id : (current + 1) % RADIO_TRACK_COUNT;
}

void radio_start_transition(RadioEngine *r, int next_track, float fade_sec)
{
    if (next_track < 0 || next_track >= RADIO_TRACK_COUNT) {
        return;
    }
    int other = 1 - r->cur_deck;
    /* Start incoming track gently at bar 0 (or bar 16 on manual fast skip for instant groove) */
    int start_bar = (fade_sec < 4.0f && r->mode != RADIO_MODE_AMBIENT) ? radio_tracks[next_track].intro_bars : 0;
    radio_deck_start(&r->decks[other], next_track, r->sample_rate, rng_next(&r->rng), start_bar);
    r->transitioning = true;
    r->xfade = 0.0f;
    r->xfade_dur = fade_sec > 0.5f ? fade_sec : 0.5f;
    r->change_serial++;
    r->tracks_played++;
    r->switch_cooldown = 18.0f; /* hysteresis cooldown against thrashing */
    radio_record_history(r, next_track);
}
