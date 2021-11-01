#include <stddef.h>
#include <syscall.h>
#include <types.h>
#include <stdio.h>
#include <malloc.h>
#include <ipc.h>
#include <gato/render.h>
#include <list.h>
#include <event.h>
#include <input-event-codes.h>
#include <wm.h>

#define wm_window_create ipc_wm_window_create
#define wm_window_destory ipc_wm_window_destory
#define wm_window_config_set ipc_wm_window_config_set
#define wm_window_config_get ipc_wm_window_config_get
#define wm_window_show ipc_wm_window_show
#define wm_window_hide ipc_wm_window_hide
#define wm_window_update ipc_wm_window_update
#define wm_window_raise ipc_wm_window_raise
#define wm_window_move ipc_wm_window_move

#define window_t ipc_window_t

typedef struct window_t
{
    struct list_head node;
    struct window_config_t config;
    wid_t id;
    slot_t vmo;
    slot_t event;
    surface_t surface[1];
    color_t bg;
} window_t;

struct window_manager_t
{
    struct list_head win_list;
    struct window_t *win_ids[WID_MAX];
    surface_t base[1];
    color_t bg;
    wid_t cursor;
    region_t update;
} wm = {
    .cursor = WID_INVALID,
    .update = {0, 0, 0, 0},
};

static void wm_init(surface_t *base)
{
    wm.base[0] = *base;
    wm.bg = RGB(0x8e3a81);
    wm.update = (region_t){0, 0, base->width, base->height};
    init_list_head(&wm.win_list);
}

static void wm_cursor(wid_t id)
{
    wm.cursor = id;
}

static wid_t wid_alloc(window_t *w)
{
    wid_t id = WID_INVALID;

    for (wid_t i = 0; i < WID_MAX; i++)
    {
        if (wm.win_ids[i] == NULL)
        {
            id = i;
            w->id = id;
            wm.win_ids[i] = w;
            break;
        }
    }

    return id;
}

static void wid_free(wid_t id)
{
    if (id < WID_MAX)
    {
        if (wm.win_ids[id])
        {
            wm.win_ids[id] = NULL;
        }
    }
}

static window_t *win_get(wid_t id)
{
    if (id < WID_MAX)
    {
        return wm.win_ids[id];
    }
    return NULL;
}

static void wm_flush(void)
{
    if (region_isempty(wm.update))
        return;

    surface_clear(wm.base, wm.bg, wm.update.x, wm.update.y, wm.update.w, wm.update.h);

    window_t *win;
    list_for_each_entry(win, &wm.win_list, node)
    {
        surface_blit_region_xy(wm.base, win->surface, wm.update, win->config.x, win->config.y);
        win->config.prev_x = win->config.x;
        win->config.prev_y = win->config.y;
    }

    wm.update = (region_t){0, 0, 0, 0};
}

static void wm_merge_update_region(region_t r)
{
    wm.update = region_union(r, wm.update);
}

static wid_t wm_window_is_hit(int x, int y)
{
    window_t *w = NULL;
    list_for_each_entry_reverse(w, &wm.win_list, node)
    {
        if (region_hit((region_t){w->config.prev_x, w->config.prev_y, w->surface->width, w->surface->height}, x, y))
        {
            if (w->id != wm.cursor)
            {
                return w->id;
            }
        }
    }

    return WID_INVALID;
}

static void wm_send_event(wid_t id, wm_event_t e)
{
    window_t *w = win_get(id);

    if (w && w->event > 0)
    {
        usys_fifo_write(w->event, (unsigned char *)&e, sizeof(wm_event_t));
    }
}

wid_t wm_window_create(int x, int y, int width, int height, color_t bg)
{
    window_t *w = calloc(1, sizeof(window_t));

    w->config.x = x;
    w->config.y = y;
    w->config.width = width;
    w->config.height = height;
    w->bg = bg;
    w->vmo = usys_vmo_create(width * height * sizeof(color_t), VMO_DATA);
    // w->event = usys_fifo_create(sizeof(struct wm_event_t) * 64);
    init_list_head(&w->node);

    color_t *pixel = (color_t *)usys_vmo_map(w->vmo, NULL, VM_READ | VM_WRITE, 0);
    surface_wrap(w->surface, pixel, width, height);
    surface_clear(w->surface, bg, 0, 0, width, height);
    return wid_alloc(w);
}

wid_t wm_window_create_with_connect(int x, int y, int width, int height, color_t bg, slot_t client, window_connect_t *connect)
{
    window_t *w = calloc(1, sizeof(window_t));

    w->config.x = x;
    w->config.y = y;
    w->config.width = width;
    w->config.height = height;
    w->bg = bg;
    w->vmo = usys_vmo_create(width * height * sizeof(color_t), VMO_DATA);
    w->event = usys_fifo_create(sizeof(struct input_event_t) * 64);
    init_list_head(&w->node);

    color_t *pixel = (color_t *)usys_vmo_map(w->vmo, NULL, VM_READ | VM_WRITE, 0);
    surface_wrap(w->surface, pixel, width, height);
    surface_clear(w->surface, bg, 0, 0, width, height);

    if (connect)
    {
        connect->event = usys_slot_copy(client, w->event);
        connect->vmo = usys_slot_copy(client, w->vmo);
    }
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

    if (wm.cursor != WID_INVALID)
    {
        window_t *cursor = win_get(wm.cursor);
        list_del_init(&w->node);
        list_add_tail(&w->node, &cursor->node);
    }
    else
        list_add_tail(&w->node, &wm.win_list);

    wm_merge_update_region((region_t){w->config.prev_x, w->config.prev_y, w->surface->width, w->surface->height});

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

void wm_window_update(wid_t id)
{
    window_t *w = win_get(id);
    region_t r1 = {w->config.x, w->config.y, w->surface->width, w->surface->height};
    region_t r2 = {w->config.prev_x, w->config.prev_y, w->surface->width, w->surface->height};

    // surface_clear(wm.base, wm.bg, 0, 0, wm.base->width, wm.base->height);

    if (region_isempty(region_intersect(r1, r2)))
    {
        wm_merge_update_region(r1);
        wm_merge_update_region(r2);
    }
    else
    {
        wm_merge_update_region(region_union(r1, r2));
    }
}

void wm_window_raise(wid_t id)
{
    window_t *w = win_get(id);
    window_t *cursor = win_get(wm.cursor);

    list_del_init(&w->node);
    list_add_tail(&w->node, &cursor->node);
    wm_merge_update_region((region_t){w->config.prev_x, w->config.prev_y, w->surface->width, w->surface->height});
}

void wm_window_move(wid_t id, int dx, int dy)
{
    window_t *w = win_get(id);
    w->config.x += dx;
    w->config.y += dy;
    wm_window_update(id);
}

u64_t wm_dispatch(ipc_msg_t *ipc_msg)
{
    struct wm_request *fr = ipc_get_msg_data(ipc_msg);

    switch (fr->req)
    {
    case WM_WINDOW_CREATE:
    {
        GET_WM_REQUEST(param, WM_WINDOW_CREATE, fr);
        return wm_window_create_with_connect(param->x, param->y, param->width, param->height, param->bg, ipc_msg->client_slot, &param->connect);
    }
    case WM_WINDOW_DESTORY:
    {
        GET_WM_REQUEST(param, WM_WINDOW_DESTORY, fr);
        wm_window_destory(param->id);
        break;
    }
    case WM_WINDOW_CONFIG_SET:
    {
        GET_WM_REQUEST(param, WM_WINDOW_CONFIG_SET, fr);
        return wm_window_config_set(param->id, &param->config);
    }
    case WM_WINDOW_CONFIG_GET:
    {
        GET_WM_REQUEST(param, WM_WINDOW_CONFIG_GET, fr);
        return wm_window_config_get(param->id, &param->config);
    }
    case WM_WINDOW_SHOW:
    {
        GET_WM_REQUEST(param, WM_WINDOW_SHOW, fr);
        return wm_window_show(param->id);
    }
    case WM_WINDOW_HIDE:
    {
        GET_WM_REQUEST(param, WM_WINDOW_HIDE, fr);
        return wm_window_hide(param->id);
    }
    case WM_WINDOW_UPDATE:
    {
        GET_WM_REQUEST(param, WM_WINDOW_UPDATE, fr);
        wm_window_update(param->id);
        break;
    }
    case WM_WINDOW_RAISE:
    {
        GET_WM_REQUEST(param, WM_WINDOW_RAISE, fr);
        wm_window_raise(param->id);
        break;
    }
    case WM_WINDOW_MOVE:
    {
        GET_WM_REQUEST(param, WM_WINDOW_MOVE, fr);
        wm_window_move(param->id, param->dx, param->dy);
        break;
    }
    default:
        printf("Exception req:%d\n", fr->req);
        return -1;
    }
    return 0;
}

static wid_t wm_window_click(int x, int y)
{
    wid_t id = wm_window_is_hit(x, y);

    if (id != WID_INVALID)
        wm_window_raise(id);

    return id;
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
    static int a[][4] = {
        {50, 50, 250, 180},
        {250, 150, 250, 180},
        {150, 200, 250, 180},
    };

    for (int i = 0; i < sizeof(a) / sizeof(a[0]); i++)
    {
        wid_t id = wm_window_create(a[i][0], a[i][1], a[i][2], a[i][3], ARGB(0));
        draw_win_framewire(id);
        wm_window_show(id);
    }

    // for (int i = 0; i < 50; i++)
    // {
    //     wid_t id = wm_window_create(50 + i * 4, 50 + i * 4, 250, 180, ARGB(0));
    //     draw_win_framewire(id);
    //     wm_window_show(id);
    // }
}

static wid_t draw_cursor(int x, int y)
{
    wid_t id = wm_window_create(x, y, 16, 25, ARGB(0));
    window_t *win = win_get(id);

    draw_polygon(win->surface, (point_t[]){{0, 0}, {14.2, 14.2}, {8.4, 14.3}, {12.9, 23.1}, {9.6, 25.0}, {4.6, 15.8}, {0, 19.4}}, 7, (style_t){
        fill_color : RGB(0xffffff),
        stroke_color : RGB(0),
        stroke_width : 0.5,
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
    wm_window_update(id);
}

void do_wm_event_loop()
{
    u64_t addr = usys_framebuffer_create(0);
    printf("usys_framebuffer_create %p\n", addr);

    uint32_t width, height, stride;
    usys_framebuffer_get_info(&width, &height, &stride);
    printf("[%d %d %d]\n", width, height, stride);
    int prev_mouse_x = width / 2, prev_mouse_y = height / 2;

    surface_t *base = &(surface_t){0};
    surface_wrap(base, (color_t *)addr, width, height);

    wm_init(base);
    draw_wins(base);

    wid_t cursor = draw_cursor(prev_mouse_x, prev_mouse_y);
    wm_cursor(cursor);

    wm_flush();
    usys_framebuffer_present();

    int event = usys_event_create();
    int is_press = 0;
    wid_t focused_wid = WID_INVALID;

    while (1)
    {
        struct input_event_t e;
        struct kobj_poll_desc_t desc = {
            .slot = event,
            .signals = 1,
        };
        usys_object_wait_many(&desc, 1);

        int mouse_x = prev_mouse_x;
        int mouse_y = prev_mouse_y;
        int dx = 0, dy = 0;
        while (1)
        {
            int ret = usys_event_read(&e);
            if (ret <= 0)
                break;
            if (e.type == EV_REL)
            {

                if (e.code == REL_X)
                {
                    dx += (int)e.value;
                }
                else if (e.code == REL_Y)
                {
                    dy += (int)e.value;
                }
            }
            if (e.type == EV_ABS)
            {
                if (e.code == ABS_X)
                {
                    dx = (int)e.value - mouse_x;
                }
                else if (e.code == ABS_Y)
                {
                    dy = (int)e.value - mouse_y;
                }
            }
            else if (e.type == EV_KEY)
            {
                if (e.code == BTN_LEFT || e.code == BTN_RIGHT)
                {
                    if (e.value == 1)
                    {
                        is_press = 1;
                        printf("[down]\n");
                        focused_wid = wm_window_click(mouse_x, mouse_y);
                        if (focused_wid != WID_INVALID)
                        {
                            window_t *win = win_get(focused_wid);
                            wm_send_event(
                                focused_wid,
                                (wm_event_t){
                                    .type = WM_MOUSEBUTTONDOWN_EVENT,
                                    .mouse_buttondown_event = {
                                        .x = mouse_x - win->config.prev_x,
                                        .y = mouse_y - win->config.prev_y,
                                        .code = e.code,
                                    },
                                });
                        }
                    }
                    else
                    {
                        is_press = 0;
                        printf("[up]\n");
                    }
                }
                else
                {
                    if (e.value == 1)
                    {
                        wm_send_event(
                            focused_wid,
                            (wm_event_t){
                                .type = WM_KEYDOWN_EVENT,
                                .keydown_event = {
                                    .code = e.code,
                                },
                            });
                    }
                    else
                    {
                        wm_send_event(
                            focused_wid,
                            (wm_event_t){
                                .type = WM_KEYUP_EVENT,
                                .keyup_event = {
                                    .code = e.code,
                                },
                            });
                    }
                }
            }
        }

        mouse_x = clamp(mouse_x + dx, 1, wm.base->width - 1);
        mouse_y = clamp(mouse_y + dy, 1, wm.base->height - 1);

        int real_dx = mouse_x - prev_mouse_x;
        int real_dy = mouse_y - prev_mouse_y;

        if ((real_dx || real_dy))
        {
            wid_t id = wm_window_is_hit(prev_mouse_x, prev_mouse_y);
            if (id != WID_INVALID)
            {
                if (is_press)
                {
                    wm_window_move(id, real_dx, real_dy);
                }

                wm_send_event(
                    id,
                    (wm_event_t){
                        .type = WM_ABS_EVENT,
                        .abs_event = {
                            .x = mouse_x,
                            .y = mouse_y,
                        },
                    });
            }

            move_cursor(cursor, mouse_x, mouse_y);
        }

        prev_mouse_x = mouse_x;
        prev_mouse_y = mouse_y;

        wm_flush();
        usys_framebuffer_present();
    }
}