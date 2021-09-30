#pragma once

#include <types.h>

enum event_type_t
{
    EVENT_TYPE_MOUSE_DOWN = 0x0300,
    EVENT_TYPE_MOUSE_MOVE = 0x0301,
    EVENT_TYPE_MOUSE_UP = 0x0302,
    EVENT_TYPE_MOUSE_WHEEL = 0x0303,

};

enum
{
    MOUSE_BUTTON_LEFT = (0x1 << 0),
    MOUSE_BUTTON_RIGHT = (0x1 << 1),
    MOUSE_BUTTON_MIDDLE = (0x1 << 2),
    MOUSE_BUTTON_X1 = (0x1 << 3),
    MOUSE_BUTTON_X2 = (0x1 << 4),
};

struct event_t
{
    enum event_type_t type;

    union
    {
        struct
        {
            s32_t x, y;
            u32_t button;
        } mouse_down;

        struct
        {
            s32_t x, y;
        } mouse_move;

        struct
        {
            s32_t x, y;
            u32_t button;
        } mouse_up;

        struct
        {
            s32_t dx, dy;
        } mouse_wheel;
    } e;
};

void push_event_mouse_button_down(s32_t x, s32_t y, u32_t button);
void push_event_mouse_button_up(s32_t x, s32_t y, u32_t button);
void push_event_mouse_move(s32_t x, s32_t y);
void push_event_mouse_wheel(s32_t dx, s32_t dy);
void push_event(struct event_t *e);