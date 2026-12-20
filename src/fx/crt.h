#ifndef RATOS_CRT_H
#define RATOS_CRT_H

#include <stdbool.h>

#include "raylib.h"

/* Optional CRT look, applied after the grid is drawn: phosphor
 * persistence (ghosting), glow, scanlines, curvature, vignette and a
 * faint flicker. It only decorates: turned off, the screen shows exactly
 * the same information. */
typedef struct {
    bool ready;
    Shader persist;
    Shader crt;
    RenderTexture2D history[2];
    int current;
    int loc_previous;
    int loc_decay;
    int loc_src_size;
    int loc_time;
    int loc_curvature;
    int loc_scanlines;
    int loc_glow;
    int loc_flicker;
    int loc_noise;
    int loc_vignette;
} Crt;

typedef struct {
    float time;
    float decay;     /* phosphor persistence, 0 = none, 0.9 = long trails */
    float curvature;
    float scanlines;
    float glow;
    float flicker;
    float noise;
    float vignette;  /* darkening toward the corners, 0 to 1 */
} CrtParams;

/* level 1 is soft, for reading; 3 is an old monitor. */
CrtParams crt_params(int level, bool reduce_motion);

/* The same look with the parts that blur or move letters almost gone.
 * amount goes from 0 (as it is) to 1 (for reading code). */
CrtParams crt_soften(CrtParams p, float amount);

bool crt_init(Crt *crt, int width, int height);
void crt_resize(Crt *crt, int width, int height);
void crt_free(Crt *crt);

/* Runs the persistence pass. Call outside BeginDrawing. */
void crt_update(Crt *crt, Texture2D source, const CrtParams *params);

/* Draws the processed frame into dest on the screen. Call inside BeginDrawing. */
void crt_draw(Crt *crt, Rectangle dest, const CrtParams *params);

#endif
