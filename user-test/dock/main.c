#include <vfs.h>

#include <input-event-codes.h>
#include <wm.h>
#include <gato/surface.h>
#include <gato/render.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <malloc.h>
#include <types.h>

#define W 640
#define H 120
#define N 5

#define fclampf(v, a, b) fminf(fmaxf(a, v), b)

static void draw_icon(surface_t *base, float size, float x, float y)
{
    float scale = size / 60.0;

    draw_rectangle(base, x + 5 * scale, y + 5 * scale, size - 10 * scale, size - 10 * scale, 10, (style_t){
        fill_color : RGB(0xFF00BFA5),
        border_radius : {1, 1, 1, 1},
        stroke_color : ARGB(0x2FB2B2B2),
        stroke_width : 1,
    });
}

static float calc(int dis)
{
    return fclampf(fabsf(60 * 1.8 - 0.25 * fabsf(dis)), 60, 60 * 1.8);
}

static float f(float x, float b, float A)
{
    float f1 = x;
    float f2 = 0;
    float k = 130;

    if ((x > b - k) && (x < b + k))
    {
        f2 = A * sinf(3.1415926f * (x - b) / (2 * k)) + A;
    }
    else if (x >= b + k)
    {
        f2 = 2 * A;
    }

    return f1 + f2;
}

void dock(surface_t *base, int m_x, int m_y)
{
    surface_clear(base, ARGB(0), 0, 0, base->width, base->height);
    int fps = 30;
    float size[N] = {0};
    float w[N] = {0};
    float off[N] = {0};

    int total = 0;

    for (int i = 0; i < N; i++)
    {
        w[i] = 60;
        size[i] = 60;
    }

    float left = W / 2 - 60 * N / 2.0;
    float right = W / 2 + 60 * N / 2.0;
    static float A = 0;

    if (m_x < left || m_x > right || m_y < H - 70 || m_y > H - 10)
    {
        A = fclampf(A - 8 * 40.0 / fps, 0, 60);
    }
    else
    {
        A = fclampf(A + 8 * 40.0 / fps, 0, 60);
    }

    float center = f(m_x, m_x, A);

    for (int i = 0, x = W / 2 - 60 * N / 2.0; i < N; i++)
    {
        float d1 = f(x, m_x, A) - center;
        off[i] = d1;
        x += w[i];
        float d2 = f(x, m_x, A) - center;
        size[i] = d2 - d1;
    }

    draw_rectangle(base, m_x + off[0], H - 60 - 10, size[N - 1] + off[N - 1] - off[0], 60, 10, (style_t){
        fill_color : ARGB(0x2fD2D2D2),
        border_radius : {1, 1, 1, 1},
        stroke_color : ARGB(0x2FB2B2B2),
        stroke_width : 1,
        // shadow : (shadow_t[]){0, 0, 10, RGB(0x0)},
        // n_shadow : 1,
        // background_blur : 20
    });

    for (int i = 0; i < N; i++)
    {
        draw_icon(base, size[i], m_x + off[i], H - size[i] - 10);
    }
}

int main(int argc, char **argv)
{
    do_wm_init();
    window_t *win = wm_window_create(0, 480 - H, W, H, ARGB(0));
    wm_window_event_mask_set(win, WM_ABS_EVENT | WM_MOUSEBUTTONDOWN_EVENT);
    wm_window_show(win);
    surface_t *base = surface_alloc(W, H);
    while (1)
    {
        wm_event_t e;
        wm_window_poll_event(win, &e);

        if (WM_ABS_EVENT == e.type)
        {
            dock(base, e.abs_event.x, e.abs_event.y);
            surface_cover(win->connect.surface, base, 0, 0);
            wm_window_update(win);
        }
    }
    return 0;
}