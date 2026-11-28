#include <stddef.h>
#include <syscall.h>
#include <types.h>
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <ipc.h>
#include <gato/render.h>
#include <list.h>
#include <event.h>
#include <input-event-codes.h>
#include <wm-types.h>
#include "wm-private.h"

struct window_manager_t wm = {
    .cursor = WID_INVALID,
    .update = {0, 0, 0, 0},
};

static void wm_init(surface_t *base)
{
    wm.base[0] = *base;
    wm.bg = RGB(0x4F6D8C);
    wm.update = (region_t){0, 0, base->width, base->height};
    wm.event = usys_fifo_create(sizeof(struct wm_render_event_t) * 64);
    init_list_head(&wm.win_list);
}

static void wm_cursor(wid_t id)
{
    wm.cursor = id;
}

wid_t wid_alloc(window_t *w)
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

void wid_free(wid_t id)
{
    if (id < WID_MAX)
    {
        if (wm.win_ids[id])
        {
            wm.win_ids[id] = NULL;
        }
    }
}

window_t *win_get(wid_t id)
{
    if (id < WID_MAX)
    {
        return wm.win_ids[id];
    }
    return NULL;
}

void wm_raise(wid_t id)
{
    window_t *w = win_get(id);

    if (!w)
        return;

    if (wm.cursor != WID_INVALID)
    {
        window_t *cursor = win_get(wm.cursor);
        list_del_init(&w->node);
        list_add_tail(&w->node, &cursor->node);
    }
    else
        list_add_tail(&w->node, &wm.win_list);
}

static void wm_send_event(wid_t id, wm_event_t e)
{
    window_t *w = win_get(id);

    if (w && w->event > 0)
    {
        usys_fifo_write(w->event, (unsigned char *)&e, sizeof(wm_event_t));
    }
}

void wm_send_render_event(struct wm_render_event_t e)
{
    usys_fifo_write(wm.event, (unsigned char *)&e, sizeof(struct wm_render_event_t));
}

static void wm_merge_update_region(region_t r);

#define WM_BUTTON_SIZE 12
#define WM_BUTTON_GAP 8
#define WM_BUTTON_LEFT 8
#define WM_WINDOW_RADIUS 10

static region_t wm_window_title_rect(window_t *w)
{
    if (!w->decorated)
        return (region_t){0, 0, 0, 0};

    if (w->maximized)
        return (region_t){0, 0, wm.base->width, WM_TITLE_HEIGHT};

    return (region_t){w->config.x, w->config.y - WM_TITLE_HEIGHT, w->config.width, WM_TITLE_HEIGHT};
}

static region_t wm_window_content_rect(window_t *w)
{
    if (!w->maximized)
        return (region_t){w->config.x, w->config.y, w->config.width, w->config.height};

    int avail_w = wm.base->width;
    int avail_h = wm.base->height - WM_TITLE_HEIGHT;
    float sx = (float)avail_w / w->config.width;
    float sy = (float)avail_h / w->config.height;
    float s = sx < sy ? sx : sy;
    int ww = (int)(w->config.width * s);
    int hh = (int)(w->config.height * s);

    return (region_t){(avail_w - ww) / 2, WM_TITLE_HEIGHT + (avail_h - hh) / 2, ww, hh};
}

static region_t wm_close_rect(window_t *w)
{
    region_t t = wm_window_title_rect(w);
    return (region_t){
        t.x + WM_BUTTON_LEFT,
        t.y + (t.h - WM_BUTTON_SIZE) / 2,
        WM_BUTTON_SIZE,
        WM_BUTTON_SIZE,
    };
}

static region_t wm_max_rect(window_t *w)
{
    region_t c = wm_close_rect(w);
    return (region_t){c.x + WM_BUTTON_SIZE + WM_BUTTON_GAP, c.y, WM_BUTTON_SIZE, WM_BUTTON_SIZE};
}

static void wm_window_event_coords(window_t *w, int x, int y, int *ex, int *ey)
{
    region_t c = wm_window_content_rect(w);

    if (w->maximized)
    {
        *ex = (x - c.x) * w->config.width / c.w;
        *ey = (y - c.y) * w->config.height / c.h;
    }
    else
    {
        *ex = x - c.x;
        *ey = y - c.y;
    }

    *ex = clamp(*ex, 0, w->config.width - 1);
    *ey = clamp(*ey, 0, w->config.height - 1);
}

static int wm_inside_rounded(region_t f, int radius, int x, int y)
{
    if (!region_hit(f, x, y))
        return 0;

    int r = radius;
    if (r * 2 > f.w)
        r = f.w / 2;
    if (r * 2 > f.h)
        r = f.h / 2;
    if (r <= 0)
        return 1;

    int left = f.x + r;
    int right = f.x + f.w - r;
    int top = f.y + r;
    int bottom = f.y + f.h - r;

    if (x < left && y < top)
    {
        int dx = x - left;
        int dy = y - top;
        return dx * dx + dy * dy <= r * r;
    }
    if (x >= right && y < top)
    {
        int dx = x - right;
        int dy = y - top;
        return dx * dx + dy * dy <= r * r;
    }
    if (x < left && y >= bottom)
    {
        int dx = x - left;
        int dy = y - bottom;
        return dx * dx + dy * dy <= r * r;
    }
    if (x >= right && y >= bottom)
    {
        int dx = x - right;
        int dy = y - bottom;
        return dx * dx + dy * dy <= r * r;
    }

    return 1;
}

static void wm_blit_window(window_t *w)
{
    region_t frame = wm_window_frame(w);
    region_t target = wm_window_content_rect(w);
    region_t upd = region_intersect(wm.update, target);
    upd = region_intersect(upd, (region_t){0, 0, wm.base->width, wm.base->height});

    if (region_isempty(upd))
        return;

    int radius = w->decorated ? WM_WINDOW_RADIUS : 0;

    for (int y = upd.y; y < upd.y + upd.h; y++)
    {
        for (int x = upd.x; x < upd.x + upd.w; x++)
        {
            if (!wm_inside_rounded(frame, radius, x, y))
                continue;

            int sx, sy;

            if (w->maximized)
            {
                sx = (x - target.x) * w->surface->width / target.w;
                sy = (y - target.y) * w->surface->height / target.h;
            }
            else
            {
                sx = x - target.x;
                sy = y - target.y;
            }

            if (sx < 0 || sx >= w->surface->width || sy < 0 || sy >= w->surface->height)
                continue;

            color_t c = w->surface->pixels[sy * w->surface->width + sx];
            blend(&wm.base->pixels[y * wm.base->width + x], &c);
        }
    }
}

static void wm_draw_title(window_t *w)
{
    if (!w->decorated)
        return;

    region_t t = wm_window_title_rect(w);

    draw_rectangle(wm.base, t.x, t.y, t.w, t.h, (float[4]){WM_WINDOW_RADIUS, WM_WINDOW_RADIUS, 0, 0}, NULL, (style_t){
        .fill_color = RGB(0x24212A),
    });

    draw_line(wm.base, (point_t){t.x, t.y + t.h - 1}, (point_t){t.x + t.w, t.y + t.h - 1}, (style_t){
        .stroke_color = ARGB(0x22FFFFFF),
        .stroke_width = 1,
    });

    region_t cr = wm_close_rect(w);
    region_t mr = wm_max_rect(w);

    draw_circle(wm.base, cr.x + cr.w / 2.0, cr.y + cr.h / 2.0, cr.w / 2.0, (style_t){
        .fill_color = RGB(0xFF5F57),
    });
    draw_circle(wm.base, mr.x + mr.w / 2.0, mr.y + mr.h / 2.0, mr.w / 2.0, (style_t){
        .fill_color = RGB(0x28C840),
    });

    int max_chars = (t.w - (mr.x + mr.w - t.x) - 12) / 8;
    if (max_chars < 1)
        max_chars = 1;
    if (max_chars > WM_WINDOW_TITLE_MAX - 1)
        max_chars = WM_WINDOW_TITLE_MAX - 1;

    char title[WM_WINDOW_TITLE_MAX];
    strncpy(title, w->title, max_chars);
    title[max_chars] = '\0';

    int tw = strlen(title) * 8;
    int tx = t.x + (t.w - tw) / 2;
    if (tx < mr.x + mr.w + 6)
        tx = mr.x + mr.w + 6;

    draw_text(wm.base, tx, t.y + 5, title, 0.9, RGB(0xE8E6F0));
}

static void wm_draw_frame_border(window_t *w)
{
    if (!w->decorated)
        return;

    region_t f = wm_window_frame(w);

    draw_rectangle(wm.base, f.x, f.y, f.w, f.h, (float[4]){WM_WINDOW_RADIUS, WM_WINDOW_RADIUS, WM_WINDOW_RADIUS, WM_WINDOW_RADIUS}, NULL, (style_t){
        .fill_color = ARGB(0),
        .stroke_color = ARGB(0x48FFFFFF),
        .stroke_width = 1,
    });
}

/*
 * Ask the client to close.  Do not destroy the window here: the client may
 * need to flush state or show a confirmation.  The client acknowledges by
 * sending WM_WINDOW_DESTORY; if it is blocked/crashed, the event loop below
 * removes the window after WM_CLOSE_TIMEOUT_MS.
 */
static void wm_window_request_close(wid_t id)
{
    window_t *w = win_get(id);

    if (!w || w->close_pending)
        return;

    w->close_pending = TRUE;
    w->close_deadline = usys_deadline_after(ms_to_kduration(WM_CLOSE_TIMEOUT_MS)).tv64;
    wm_send_event(id, (wm_event_t){.type = WM_CLOSE_EVENT});
}

static void wm_window_toggle_maximize(wid_t id)
{
    window_t *w = win_get(id);

    if (!w || !w->decorated)
        return;

    region_t old = wm_window_frame(w);
    w->maximized = !w->maximized;
    wm_raise(id);
    wm_merge_update_region(region_union(old, wm_window_frame(w)));
    wm_merge_update_region((region_t){0, 0, wm.base->width, wm.base->height});
}

static void wm_expire_close_requests(void)
{
    ktime_t now = usys_clock_get_monotonic();
    window_t *w, *next;

    list_for_each_entry_safe(w, next, &wm.win_list, node)
    {
        if (w->close_pending && now.tv64 >= w->close_deadline)
        {
            printf("[close timeout %d]\n", w->id);
            wm_window_destroy(w->id);
        }
    }
}

static void wm_flush(void)
{
    window_t *win;

    if (region_isempty(wm.update))
        return;

    surface_clear(wm.base, wm.bg, wm.update.x, wm.update.y, wm.update.w, wm.update.h);

    list_for_each_entry(win, &wm.win_list, node)
    {
        if (win->maximized)
        {
            wm_blit_window(win);
            wm_draw_title(win);
            wm_draw_frame_border(win);
        }
        else
        {
            wm_draw_title(win);
            wm_blit_window(win);
            wm_draw_frame_border(win);
        }
    }

    // list_for_each_entry(win, &wm.win_list, node)
    // {
    //     if (win->config.event_mask & WM_FLUSH_EVENT)
    //     {
    //         wm_send_event(
    //             win->id,
    //             (wm_event_t){
    //                 .type = WM_FLUSH_EVENT,
    //             });
    //     }
    // }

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
        if (region_hit(wm_window_frame(w), x, y))
        {
            if (w->id != wm.cursor)
            {
                return w->id;
            }
        }
    }

    return WID_INVALID;
}

static wid_t wm_window_create(int x, int y, int width, int height, color_t bg)
{
    window_t *w = calloc(1, sizeof(window_t));

    w->config.x = x;
    w->config.y = y;
    w->config.width = width;
    w->config.height = height;
    w->bg = bg;
    w->decorated = FALSE;
    w->maximized = FALSE;
    w->vmo = usys_vmo_create(width * height * sizeof(color_t), VMO_DATA);
    // w->event = usys_fifo_create(sizeof(struct wm_event_t) * 64);
    init_list_head(&w->node);

    color_t *pixel = (color_t *)usys_vmo_map(w->vmo, NULL, PROT_READ | PROT_WRITE, 0);
    surface_wrap(w->surface, pixel, width, height);
    surface_clear(w->surface, bg, 0, 0, width, height);
    return wid_alloc(w);
}

static void wm_window_raise(wid_t id)
{
    window_t *w = win_get(id);
    window_t *cursor = win_get(wm.cursor);

    list_del_init(&w->node);
    list_add_tail(&w->node, &cursor->node);
    wm_merge_update_region(wm_window_frame(w));
}

static wid_t wm_window_click(int x, int y)
{
    wid_t id = wm_window_is_hit(x, y);

    if (id != WID_INVALID)
        wm_window_raise(id);

    return id;
}

static void wm_window_move(wid_t id, int dx, int dy)
{
    window_t *w = win_get(id);

    if (!w || w->maximized)
        return;

    region_t r1 = wm_window_frame(w);
    w->config.x += dx;
    w->config.y += dy;
    region_t r2 = wm_window_frame(w);
    wm_merge_update_region(region_union(r1, r2));
}

static bool_t wm_window_show(wid_t id)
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
    {
        list_del_init(&w->node);
        list_add_tail(&w->node, &wm.win_list);
    }

    wm_merge_update_region(wm_window_frame(w));

    return TRUE;
}

static wid_t draw_cursor(int x, int y)
{
    wid_t id = wm_window_create(x, y, 16, 25, ARGB(0));
    window_t *win = win_get(id);
#if QEMU_VIRTIO
    draw_polygon(win->surface, (point_t[]){{0, 0}, {14.2, 14.2}, {8.4, 14.3}, {12.9, 23.1}, {9.6, 25.0}, {4.6, 15.8}, {0, 19.4}}, 7, (style_t){
        fill_color : RGB(0xffffff),
        stroke_color : RGB(0),
        stroke_width : 0.5,
    });
#endif
    wm_window_show(id);
    return id;
}

static void move_cursor(wid_t id, int x, int y)
{
    window_t *w = win_get(id);

    if (x >= 0 && x < wm.base->width && y >= 0 && y < wm.base->height)
    {
        region_t r1 = {w->config.x, w->config.y, w->surface->width, w->surface->height};
        region_t r2 = {x, y, w->surface->width, w->surface->height};

        w->config.x = x;
        w->config.y = y;
        wm_merge_update_region(region_union(r1, r2));
    }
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

    wid_t cursor = draw_cursor(prev_mouse_x, prev_mouse_y);
    wm_cursor(cursor);

    wm_flush();
    usys_framebuffer_present();

    int event = usys_event_create();
    int is_press = 0;
    wid_t focused_wid = WID_INVALID;
    wid_t hit_wid = WID_INVALID;
    wid_t drag_wid = WID_INVALID;

    while (1)
    {
        struct input_event_t e;
        struct kobj_poll_desc_t descs[] = {
            {
                .slot = event,
                .signals = 1,
            },
            {
                .slot = wm.event,
                .signals = 1,
            },
        };

        bool_t has_close_pending = FALSE;
        window_t *pending_win;
        list_for_each_entry(pending_win, &wm.win_list, node)
        {
            if (pending_win->close_pending)
            {
                has_close_pending = TRUE;
                break;
            }
        }

        kduration_t wait_timeout = ms_to_kduration(20);
        usys_object_wait_many(descs, 2, has_close_pending ? &wait_timeout : NULL);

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
            else if (e.type == EV_ABS)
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
                        drag_wid = WID_INVALID;
                        printf("[down]\n");

                        int click_x = clamp(mouse_x + dx, 1, wm.base->width - 1);
                        int click_y = clamp(mouse_y + dy, 1, wm.base->height - 1);

                        focused_wid = wm_window_is_hit(click_x, click_y);
                        if (focused_wid != WID_INVALID)
                        {
                            window_t *win = win_get(focused_wid);
                            wm_window_raise(focused_wid);

                            if (win->decorated && region_hit(wm_close_rect(win), click_x, click_y))
                            {
                                printf("[close %d]\n", focused_wid);
                                wm_window_request_close(focused_wid);
                                focused_wid = WID_INVALID;
                            }
                            else if (win->decorated && region_hit(wm_max_rect(win), click_x, click_y))
                            {
                                printf("[maximize %d]\n", focused_wid);
                                wm_window_toggle_maximize(focused_wid);
                            }
                            else if (win->decorated && region_hit(wm_window_title_rect(win), click_x, click_y))
                            {
                                drag_wid = focused_wid;
                            }
                            else if (region_hit(wm_window_content_rect(win), click_x, click_y))
                            {
                                int ex, ey;
                                wm_window_event_coords(win, click_x, click_y, &ex, &ey);
                                wm_send_event(
                                    focused_wid,
                                    (wm_event_t){
                                        .type = WM_MOUSEBUTTONDOWN_EVENT,
                                        .mouse_buttondown_event = {
                                            .x = ex,
                                            .y = ey,
                                            .code = e.code,
                                        },
                                    });
                            }
                        }
                    }
                    else
                    {
                        is_press = 0;
                        drag_wid = WID_INVALID;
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

        while (1)
        {
            struct wm_render_event_t e;
            int ret = usys_fifo_read(wm.event, &e, sizeof(struct wm_render_event_t));
            if (ret <= 0)
                break;

            if (e.type == WM_UPDATE)
            {
                wm_merge_update_region(e.update_event.region);
            }
            else if (e.type == WM_DESTROY)
            {
                wm_window_destroy(e.destroy_event.id);
            }
        }

        mouse_x = clamp(mouse_x + dx, 1, wm.base->width - 1);
        mouse_y = clamp(mouse_y + dy, 1, wm.base->height - 1);

        int real_dx = mouse_x - prev_mouse_x;
        int real_dy = mouse_y - prev_mouse_y;

        if ((real_dx || real_dy))
        {
            wid_t hover = wm_window_is_hit(mouse_x, mouse_y);

            if (is_press && drag_wid != WID_INVALID)
            {
                wm_window_move(drag_wid, real_dx, real_dy);
            }
            else if (hover != WID_INVALID)
            {
                window_t *win = win_get(hover);

                if (region_hit(wm_window_content_rect(win), mouse_x, mouse_y) &&
                    (win->config.event_mask & WM_ABS_EVENT))
                {
                    int ex, ey;
                    wm_window_event_coords(win, mouse_x, mouse_y, &ex, &ey);
                    wm_send_event(
                        hover,
                        (wm_event_t){
                            .type = WM_ABS_EVENT,
                            .abs_event = {
                                .x = ex,
                                .y = ey,
                                .x_root = mouse_x,
                                .y_root = mouse_y,
                            },
                        });
                }
            }

            {
                window_t *win;
                list_for_each_entry(win, &wm.win_list, node)
                {
                    if (win->config.event_mask & WM_ROOT_ABS_EVENT)
                    {
                        wm_send_event(
                            win->id,
                            (wm_event_t){
                                .type = WM_ROOT_ABS_EVENT,
                                .root_abs_event = {
                                    .x_root = mouse_x,
                                    .y_root = mouse_y,
                                },
                            });
                    }
                }
            }

            if (hit_wid != WID_INVALID && hit_wid != hover)
            {
                wm_send_event(hit_wid, (wm_event_t){.type = WM_MOUSE_OUT_EVENT});
            }

            if (hover != WID_INVALID && hit_wid != hover)
            {
                wm_send_event(hover, (wm_event_t){.type = WM_MOUSE_IN_EVENT});
            }

            hit_wid = hover;

            move_cursor(cursor, mouse_x, mouse_y);
        }

        prev_mouse_x = mouse_x;
        prev_mouse_y = mouse_y;

        // A client that does not acknowledge close must not pin the window.
        wm_expire_close_requests();

        wm_flush();
        usys_framebuffer_present();
    }
}