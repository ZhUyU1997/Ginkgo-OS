#include <stddef.h>
#include <syscall.h>
#include <types.h>
#include <stdio.h>
#include <malloc.h>
#include <ipc.h>
#include <gato/render.h>
#include <list.h>

typedef int wid_t;

struct window_config_t
{
    int x, y, width, height;
};

typedef struct window_t
{
    struct list_head node;
    struct window_config_t config;
    int vmo;
    surface_t surface[1];
    color_t bg;
} window_t;

#define WM_MAX_ID 256

struct window_manager_t
{
    struct list_head win_list;
    struct window_t *win_ids[WM_MAX_ID];
    surface_t base[1];
} wm = {};

void wm_init(surface_t *base)
{
    wm.base[0] = *base;
    init_list_head(&wm.win_list);
}

void wm_update_rect(int x, int y, int w, int h)
{
}

void wm_flush(color_t bg)
{
    surface_clear(wm.base, bg, 0, 0, wm.base->width, wm.base->height);

    window_t *win;
    list_for_each_entry(win, &wm.win_list, node)
    {
        surface_blit(wm.base, win->surface, win->config.x, win->config.y);
    }
}

static wid_t wid_alloc(window_t *w)
{
    wid_t id = -1;

    for (wid_t i = 0; i < WM_MAX_ID; i++)
    {
        if (wm.win_ids[i] == NULL)
        {
            id = i;
            wm.win_ids[i] = w;
            break;
        }
    }

    return id;
}

static void wid_free(wid_t id)
{
    if (id < WM_MAX_ID)
    {
        if (wm.win_ids[id])
        {
            wm.win_ids[id] = NULL;
        }
    }
}

static window_t *win_get(wid_t id)
{
    if (id < WM_MAX_ID)
    {
        return wm.win_ids[id];
    }
    return NULL;
}

wid_t wm_window_create(int x, int y, int width, int height, color_t bg)
{
    window_t *w = malloc(sizeof(window_t));

    w->config.x = x;
    w->config.y = y;
    w->config.width = width;
    w->config.height = height;
    w->bg = bg;
    w->vmo = usys_vmo_create(width * height * sizeof(color_t), VMO_DATA);
    init_list_head(&w->node);

    color_t *pixel = (color_t *)usys_vmo_map(w->vmo, NULL, VM_READ | VM_WRITE, 0);
    surface_wrap(w->surface, pixel, width, height);
    surface_clear(w->surface, bg, 0, 0, width, height);
    return wid_alloc(w);
}

void wm_window_destory(wid_t id)
{
    window_t *w = win_get(id);

    if (w)
    {
        surface_free(w->surface);
        free(w);
        wid_free(id);
    }
}

bool_t wm_window_config_set(wid_t id, struct window_config_t *config)
{
    window_t *w = win_get(id);

    if (!w)
        return FALSE;

    w->config = *config;
    return TRUE;
}

bool_t wm_window_config_get(wid_t id, struct window_config_t *config)
{
    window_t *w = win_get(id);

    if (!w)
        return FALSE;
    *config = w->config;
    return TRUE;
}

bool_t wm_window_show(wid_t id)
{
    window_t *w = win_get(id);

    if (!w)
        return FALSE;

    list_add_tail(&w->node, &wm.win_list);
    return TRUE;
}

bool_t wm_window_hide(wid_t id)
{
    window_t *w = win_get(id);

    if (!w)
        return FALSE;

    list_del_init(&w->node);
    return TRUE;
}

static void draw_win_framewire(wid_t id)
{
    window_t *win = win_get(id);
    draw_rectangle(win->surface, 2, 2, win->config.width - 3, win->config.height - 3, 10,
                   (style_t){
                       fill_color : RGB(0xe0dfe7),
                       border_radius : {1, 1, 1, 1},
                       stroke_color : RGB(0x555555),
                       stroke_width : 1
                   });
    draw_circle(win->surface, 20, 20, 6, (style_t){
        fill_color : RGB(0xff5f58)
    });
    draw_circle(win->surface, 35, 20, 6, (style_t){
        fill_color : RGB(0xfbbd2f)
    });
    draw_circle(win->surface, 50, 20, 6, (style_t){
        fill_color : RGB(0x27c942)
    });
}

static void draw_wins(surface_t *base)
{
    wid_t id0 = wm_window_create(50, 50, 250, 180, ARGB(0));
    wid_t id1 = wm_window_create(250, 150, 250, 180, ARGB(0));
    wid_t id2 = wm_window_create(150, 200, 250, 180, ARGB(0));

    draw_win_framewire(id0);
    draw_win_framewire(id1);
    draw_win_framewire(id2);

    wm_window_show(id0);
    wm_window_show(id1);
    wm_window_show(id2);

    wm_flush(RGB(0x8e3a81));
}

static wid_t draw_cursor(int x, int y)
{
    wid_t id = wm_window_create(x, y, 16, 25, ARGB(0));
    window_t *win = win_get(id);

    draw_polygon(win->surface, (point_t[]){{0, 0}, {14.2, 14.2}, {8.4, 14.3}, {12.9, 23.1}, {9.6, 25.0}, {4.6, 15.8}, {0, 19.4}}, 7, (style_t){
        fill_color : RGB(0xffffff),
        stroke_color : RGB(0),
        stroke_width : 1,
    });
    wm_window_show(id);
    return id;
}

static void move_cursor(wid_t id, int x, int y)
{
    window_t *w = win_get(id);

    if (x >= 0 && x < wm.base->width && y >= 0 && y < wm.base->height)
    {
        w->config.x = x;
        w->config.y = y;
    }
}

static int exit_flag = 0;
int main(int argc, char **argv)
{
    u64_t addr = usys_framebuffer_create(0);
    printf("usys_framebuffer_create %p\n", addr);

    uint32_t width, height, stride;
    usys_framebuffer_get_info(&width, &height, &stride);
    printf("[%d %d %d]\n", width, height, stride);
    int mouse_x = width / 2, mouse_y = height / 2;

    surface_t *base = &(surface_t){0};
    surface_wrap(base, (color_t *)addr, width, height);

    wm_init(base);
    draw_wins(base);

    wid_t cursor = draw_cursor(mouse_x, mouse_y);
    wm_flush(RGB(0x8e3a81));

    usys_framebuffer_present();

    int event = usys_event_create();

    while (1)
    {
        struct event_t e;
        struct kobj_poll_desc_t desc = {
            .slot = event,
            .signals = 1,
        };
        usys_object_wait_many(&desc, 1);
        while (1)
        {
            int ret = usys_event_read(&e);
            if (ret <= 0)
                break;
            if (e.type == EVENT_TYPE_MOUSE_MOVE)
            {
                // printf("[%d %d]\n", e.e.mouse_move.x, e.e.mouse_move.y);
                mouse_x += e.e.mouse_move.x;
                mouse_y += e.e.mouse_move.y;
            }
        }

        // else if (e.type == EVENT_TYPE_MOUSE_DOWN)
        // {
        //     printf("[down %d]\n", e.e.mouse_down.button);
        // }
        // else if (e.type == EVENT_TYPE_MOUSE_DOWN)
        // {
        //     printf("[up %d]\n", e.e.mouse_up.button);
        // }

        usys_framebuffer_present();
        move_cursor(cursor, mouse_x, mouse_y);
        wm_flush(RGB(0x8e3a81));
    }

    while (exit_flag != 1)
        usys_yield();

    return 0;
}