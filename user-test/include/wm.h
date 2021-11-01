#pragma once

#include <types.h>
#include <stddef.h>
#include <gato/color.h>
#include <gato/surface.h>
#include <event.h>

typedef int wid_t;
#define WID_MAX 256
#define WID_INVALID WID_MAX

struct window_config_t
{
    int x, y, prev_x, prev_y, width, height;
};

typedef struct window_connect_t
{
    slot_t vmo;
    slot_t event;
    surface_t surface[1];
} window_connect_t;

typedef struct window_t
{
    window_connect_t connect;
    wid_t id;
} window_t;

enum WM_EVENT_TYPE
{
    WM_ABS_EVENT,
    WM_KEYDOWN_EVENT,
    WM_KEYUP_EVENT,
    WM_MOUSEBUTTONDOWN_EVENT,

};

typedef struct wm_event_t
{
    enum WM_EVENT_TYPE type;

    union
    {
        struct
        {
            int x;
            int y;
        } abs_event;

        struct
        {
            int code;
        } keydown_event;

        struct
        {
            int code;
        } keyup_event;
        struct
        {
            int x;
            int y;
            int code;
        } mouse_buttondown_event;
    };
} wm_event_t;

void wm_window_poll_event(window_t *win, wm_event_t *e);

////// IPC
window_t *wm_window_create(int x, int y, int width, int height, color_t bg);
void wm_window_destory(window_t *win);
bool_t wm_window_config_set(window_t *win, struct window_config_t *config);
bool_t wm_window_config_get(window_t *win, struct window_config_t *config);
bool_t wm_window_show(window_t *win);
bool_t wm_window_hide(window_t *win);
void wm_window_update(window_t *win);
void wm_window_raise(window_t *win);
void wm_window_move(window_t *win, int dx, int dy);

void do_wm_init(void);

enum WM_REQ
{
    WM_WINDOW_CREATE,
    WM_WINDOW_DESTORY,
    WM_WINDOW_CONFIG_SET,
    WM_WINDOW_CONFIG_GET,
    WM_WINDOW_SHOW,
    WM_WINDOW_HIDE,
    WM_WINDOW_UPDATE,
    WM_WINDOW_RAISE,
    WM_WINDOW_MOVE,
};

struct wm_request
{
    enum WM_REQ req;

    union
    {
        struct WM_WINDOW_CREATE_T
        {
            int x;
            int y;
            int width;
            int height;
            color_t bg;
            window_connect_t connect;
        } WM_WINDOW_CREATE;
        struct WM_WINDOW_DESTORY_T
        {
            wid_t id;
        } WM_WINDOW_DESTORY;
        struct WM_WINDOW_CONFIG_SET_T
        {
            wid_t id;
            struct window_config_t config;
        } WM_WINDOW_CONFIG_SET;
        struct WM_WINDOW_CONFIG_GET_T
        {
            wid_t id;
            struct window_config_t config;
        } WM_WINDOW_CONFIG_GET;
        struct WM_WINDOW_SHOW_T
        {
            wid_t id;
        } WM_WINDOW_SHOW;
        struct WM_WINDOW_HIDE_T
        {
            wid_t id;
        } WM_WINDOW_HIDE;
        struct WM_WINDOW_UPDATE_T
        {
            wid_t id;
        } WM_WINDOW_UPDATE;
        struct WM_WINDOW_RAISE_T
        {
            wid_t id;
        } WM_WINDOW_RAISE;
        struct WM_WINDOW_MOVE_T
        {
            wid_t id;
            int dx;
            int dy;
        } WM_WINDOW_MOVE;
    };
};

#define GET_WM_REQUEST_SIZE(tag) (offsetof(struct wm_request, tag) + sizeof(struct tag##_T))
#define GET_WM_REQUEST(name, tag, ptr) struct tag##_T *name = (&(((struct wm_request *)(ptr))->tag))