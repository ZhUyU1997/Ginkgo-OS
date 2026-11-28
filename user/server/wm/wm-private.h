#pragma once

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
#include <wm-types.h>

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
    char title[WM_WINDOW_TITLE_MAX];
    bool_t decorated;
    bool_t maximized;

    /*
     * Set by the close button.  The window stays alive until the client
     * calls WM_WINDOW_DESTORY; if it does not, the WM expires the request
     * after WM_CLOSE_TIMEOUT_MS.  This prevents a blocked/crashed client
     * from leaking an unclosable window.
     */
    bool_t close_pending;
    u64_t close_deadline;
} window_t;

struct window_manager_t
{
    struct list_head win_list;
    struct window_t *win_ids[WID_MAX];
    surface_t base[1];
    color_t bg;
    wid_t cursor;
    region_t update;
    slot_t event;
};

extern struct window_manager_t wm;

static inline region_t wm_window_frame(window_t *w)
{
    if (w->maximized)
    {
        return (region_t){0, 0, wm.base->width, wm.base->height};
    }

    int title = w->decorated ? WM_TITLE_HEIGHT : 0;
    return (region_t){w->config.x, w->config.y - title, w->config.width, w->config.height + title};
}

enum WM_RENDER_EVENT_TYPE
{
    WM_UPDATE,
    WM_DESTROY,
};

struct wm_render_event_t
{
    enum WM_RENDER_EVENT_TYPE type;
    union
    {
        struct
        {
            region_t region;
        } update_event;

        struct
        {
            wid_t id;
        } destroy_event;
    };
};

wid_t wid_alloc(window_t *w);
void wid_free(wid_t id);
window_t *win_get(wid_t id);
void wm_raise(wid_t id);
void wm_send_render_event(struct wm_render_event_t e);
void wm_window_destroy(wid_t id);
