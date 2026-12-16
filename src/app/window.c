#include "app/window.h"

#include "raylib.h"

int window_max_scale(void)
{
    int monitor = GetCurrentMonitor();
    int mw = GetMonitorWidth(monitor);
    int mh = GetMonitorHeight(monitor);
    int scale = WINDOW_SCALES;
    while (scale > 1 && (LOGICAL_W * scale > mw - 40 || LOGICAL_H * scale > mh - 120)) {
        scale--;
    }
    return scale;
}

void window_set_scale(int scale)
{
    int max = window_max_scale();
    if (scale < 1 || scale > max) {
        scale = max < 2 ? max : 2;
    }
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
        ToggleBorderlessWindowed();
    }
    int monitor = GetCurrentMonitor();
    SetWindowSize(LOGICAL_W * scale, LOGICAL_H * scale);
    SetWindowPosition((GetMonitorWidth(monitor) - LOGICAL_W * scale) / 2,
                      (GetMonitorHeight(monitor) - LOGICAL_H * scale) / 2);
}
