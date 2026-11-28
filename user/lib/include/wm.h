#pragma once

#include <types.h>
#include <stddef.h>
#include <gato/color.h>
#include <gato/surface.h>
#include <event.h>
#include <wm-types.h>
#include <syscall.h>

/*
 * Poll one event from the window.
 *
 * Return: > 0 when an event was read, 0 on timeout, < 0 on error.
 *
 * WM_CLOSE_EVENT is a normal event.  The application should finish its work
 * and acknowledge the close by calling wm_window_destory().  If it does not,
 * the WM removes the window after WM_CLOSE_TIMEOUT_MS.
 *
 * Window lifetime is owned by the WM, not by the client process: if a process
 * exits without calling wm_window_destory(), its window stays visible until
 * the user closes it.  Keep the process alive in an event loop (or explicitly
 * destroy the window) when the window must not outlive main().
 */
int wm_window_poll_event(window_t *win, wm_event_t *e, kduration_t *timeout);

////// IPC
window_t *wm_window_create(int x, int y, int width, int height, color_t bg);
window_t *wm_window_create_ex(int x, int y, int width, int height, color_t bg, const char *title, uint32_t flags);
void wm_window_destory(window_t *win);
bool_t wm_window_config_set(window_t *win, struct window_config_t *config);
void wm_window_event_mask_set(window_t *win, uint64_t event_mask);
bool_t wm_window_config_get(window_t *win, struct window_config_t *config);
bool_t wm_window_show(window_t *win);
bool_t wm_window_hide(window_t *win);
void wm_window_update(window_t *win);
void wm_window_raise(window_t *win);
void wm_window_move(window_t *win, int dx, int dy);

void do_wm_init(void);