#include "fx/crt.h"

#include <stddef.h>

#include "rlgl.h"

static const char *persist_fs =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "uniform sampler2D texture0;\n" /* this frame */
    "uniform sampler2D previous;\n" /* last processed frame */
    "uniform float decay;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec3 now = texture(texture0, fragTexCoord).rgb;\n"
    "    vec3 before = texture(previous, fragTexCoord).rgb;\n"
    "    finalColor = vec4(max(now, before * decay), 1.0);\n"
    "}\n";

static const char *crt_fs =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec2 srcSize;\n"
    "uniform float time;\n"
    "uniform float curvature;\n"
    "uniform float scanlines;\n"
    "uniform float glow;\n"
    "uniform float flicker;\n"
    "uniform float noise;\n"
    "uniform float vignette;\n"
    "out vec4 finalColor;\n"
    "float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }\n"
    "void main() {\n"
    "    vec2 c = fragTexCoord - 0.5;\n"
    "    vec2 uv = 0.5 + c * (1.0 + curvature * dot(c, c));\n"
    "    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {\n"
    "        finalColor = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "        return;\n"
    "    }\n"
    "    vec2 texel = 1.0 / srcSize;\n"
    "    vec3 color = texture(texture0, uv).rgb;\n"
    /* glow: a small blur added on top, like light bleeding through phosphor */
    "    vec3 blur = vec3(0.0);\n"
    "    for (int i = -2; i <= 2; i++) {\n"
    "        for (int j = -2; j <= 2; j++) {\n"
    "            blur += texture(texture0, uv + vec2(float(i), float(j)) * texel * 1.5).rgb;\n"
    "        }\n"
    "    }\n"
    "    color += glow * blur / 25.0;\n"
    /* scanlines: darker between source pixel rows */
    "    float line = sin(uv.y * srcSize.y * 3.14159265);\n"
    "    color *= 1.0 - scanlines * (1.0 - line * line);\n"
    /* vignette */
    "    vec2 v = uv * (1.0 - uv);\n"
    "    color *= mix(1.0, clamp(pow(v.x * v.y * 18.0, 0.22), 0.0, 1.0), vignette);\n"
    "    color *= 1.0 - flicker * (0.5 + 0.5 * sin(time * 47.0));\n"
    "    color += noise * (hash(uv * srcSize + fract(time) * 91.0) - 0.5);\n"
    "    finalColor = vec4(color, 1.0);\n"
    "}\n";

CrtParams crt_params(int level, bool reduce_motion)
{
    /* time, decay, curvature, scanlines, glow, flicker, noise, vignette */
    static const CrtParams looks[] = {
        {0.0f, 0.30f, 0.00f, 0.10f, 0.25f, 0.000f, 0.000f, 0.25f},
        {0.0f, 0.50f, 0.05f, 0.20f, 0.42f, 0.008f, 0.015f, 0.60f},
        {0.0f, 0.62f, 0.10f, 0.32f, 0.55f, 0.012f, 0.025f, 1.00f},
    };
    CrtParams p = looks[level < 1 ? 0 : level > 3 ? 2 : level - 1];
    if (reduce_motion) {
        p.flicker = 0.0f;
        p.noise = 0.0f;
    }
    return p;
}

static float toward(float from, float to, float amount)
{
    return from > to ? from + (to - from) * amount : from; /* never stronger than it was */
}

CrtParams crt_soften(CrtParams p, float amount)
{
    p.decay = toward(p.decay, 0.10f, amount);
    p.curvature = toward(p.curvature, 0.0f, amount);
    p.scanlines = toward(p.scanlines, 0.05f, amount);
    p.glow = toward(p.glow, 0.10f, amount);
    p.flicker = toward(p.flicker, 0.0f, amount);
    p.noise = toward(p.noise, 0.0f, amount);
    p.vignette = toward(p.vignette, 0.10f, amount);
    return p;
}

static bool shader_ok(Shader shader)
{
    return shader.id != 0 && shader.id != rlGetShaderIdDefault();
}

bool crt_init(Crt *crt, int width, int height)
{
    *crt = (Crt){0};
    crt->persist = LoadShaderFromMemory(NULL, persist_fs);
    crt->crt = LoadShaderFromMemory(NULL, crt_fs);
    if (!shader_ok(crt->persist) || !shader_ok(crt->crt)) {
        TraceLog(LOG_WARNING, "RatOS: CRT shaders unavailable, CRT effect disabled");
        return false;
    }

    crt->loc_previous = GetShaderLocation(crt->persist, "previous");
    crt->loc_decay = GetShaderLocation(crt->persist, "decay");
    crt->loc_src_size = GetShaderLocation(crt->crt, "srcSize");
    crt->loc_time = GetShaderLocation(crt->crt, "time");
    crt->loc_curvature = GetShaderLocation(crt->crt, "curvature");
    crt->loc_scanlines = GetShaderLocation(crt->crt, "scanlines");
    crt->loc_glow = GetShaderLocation(crt->crt, "glow");
    crt->loc_flicker = GetShaderLocation(crt->crt, "flicker");
    crt->loc_noise = GetShaderLocation(crt->crt, "noise");
    crt->loc_vignette = GetShaderLocation(crt->crt, "vignette");

    crt->ready = true;
    crt_resize(crt, width, height);
    return crt->ready;
}

/* Keep the compiled shaders while the window is being dragged. */
void crt_resize(Crt *crt, int width, int height)
{
    if (!crt->ready) return;
    crt->current = 0;
    for (int i = 0; i < 2; i++) {
        if (crt->history[i].id) UnloadRenderTexture(crt->history[i]);
        crt->history[i] = LoadRenderTexture(width, height);
        if (!IsRenderTextureValid(crt->history[i])) {
            crt_free(crt);
            return;
        }
        SetTextureFilter(crt->history[i].texture, TEXTURE_FILTER_BILINEAR);
        BeginTextureMode(crt->history[i]);
        ClearBackground(BLACK);
        EndTextureMode();
    }
    float size[2] = {(float)width, (float)height};
    SetShaderValue(crt->crt, crt->loc_src_size, size, SHADER_UNIFORM_VEC2);
}

void crt_free(Crt *crt)
{
    if (!crt->ready) {
        return;
    }
    UnloadShader(crt->persist);
    UnloadShader(crt->crt);
    UnloadRenderTexture(crt->history[0]);
    UnloadRenderTexture(crt->history[1]);
    crt->ready = false;
}

void crt_update(Crt *crt, Texture2D source, const CrtParams *params)
{
    if (!crt->ready) {
        return;
    }
    int next = 1 - crt->current;
    RenderTexture2D target = crt->history[next];
    Texture2D previous = crt->history[crt->current].texture;

    /* Render textures are stored upside down; a negative source height
     * flips them back, and both inputs share that orientation. */
    Rectangle src = {0.0f, 0.0f, (float)source.width, -(float)source.height};
    Rectangle dst = {0.0f, 0.0f, (float)target.texture.width, (float)target.texture.height};

    BeginTextureMode(target);
    BeginShaderMode(crt->persist);
    SetShaderValue(crt->persist, crt->loc_decay, &params->decay, SHADER_UNIFORM_FLOAT);
    SetShaderValueTexture(crt->persist, crt->loc_previous, previous);
    DrawTexturePro(source, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    EndShaderMode();
    EndTextureMode();

    crt->current = next;
}

void crt_draw(Crt *crt, Rectangle dest, const CrtParams *params)
{
    if (!crt->ready) {
        return;
    }
    Texture2D frame = crt->history[crt->current].texture;
    Rectangle src = {0.0f, 0.0f, (float)frame.width, -(float)frame.height};

    BeginShaderMode(crt->crt);
    SetShaderValue(crt->crt, crt->loc_time, &params->time, SHADER_UNIFORM_FLOAT);
    SetShaderValue(crt->crt, crt->loc_curvature, &params->curvature, SHADER_UNIFORM_FLOAT);
    SetShaderValue(crt->crt, crt->loc_scanlines, &params->scanlines, SHADER_UNIFORM_FLOAT);
    SetShaderValue(crt->crt, crt->loc_glow, &params->glow, SHADER_UNIFORM_FLOAT);
    SetShaderValue(crt->crt, crt->loc_flicker, &params->flicker, SHADER_UNIFORM_FLOAT);
    SetShaderValue(crt->crt, crt->loc_noise, &params->noise, SHADER_UNIFORM_FLOAT);
    SetShaderValue(crt->crt, crt->loc_vignette, &params->vignette, SHADER_UNIFORM_FLOAT);
    DrawTexturePro(frame, src, dest, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    EndShaderMode();
}
