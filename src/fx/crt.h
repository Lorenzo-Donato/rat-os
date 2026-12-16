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
} Crt;

typedef struct {
    float time;
    float decay;     /* phosphor persistence, 0 = none, 0.9 = long trails */
    float curvature;
    float scanlines;
    float glow;
    float flicker;
    float noise;
} CrtParams;

CrtParams crt_params_default(bool reduce_motion);

bool crt_init(Crt *crt, int width, int height);
void crt_free(Crt *crt);

/* Runs the persistence pass. Call outside BeginDrawing. */
void crt_update(Crt *crt, Texture2D source, const CrtParams *params);

/* Draws the processed frame into dest on the screen. Call inside BeginDrawing. */
void crt_draw(Crt *crt, Rectangle dest, const CrtParams *params);

#endif
