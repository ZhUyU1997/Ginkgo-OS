#include <core/event.h>
#include <core/class.h>
#include <core/kobject.h>
#include <task.h>
#include <log.h>
#include <fifo.h>

void push_event_mouse_button_down(s32_t x, s32_t y, u32_t button)
{
    struct event_t e;

    e.type = EVENT_TYPE_MOUSE_DOWN;
    e.e.mouse_down.x = x;
    e.e.mouse_down.y = y;
    e.e.mouse_down.button = button;
    push_event(&e);
}

void push_event_mouse_button_up(s32_t x, s32_t y, u32_t button)
{
    struct event_t e;

    e.type = EVENT_TYPE_MOUSE_UP;
    e.e.mouse_up.x = x;
    e.e.mouse_up.y = y;
    e.e.mouse_up.button = button;
    push_event(&e);
}

void push_event_mouse_move(s32_t x, s32_t y)
{
    struct event_t e;

    e.type = EVENT_TYPE_MOUSE_MOVE;
    e.e.mouse_move.x = x;
    e.e.mouse_move.y = y;
    push_event(&e);
}

void push_event_mouse_wheel(s32_t dx, s32_t dy)
{
    struct event_t e;

    e.type = EVENT_TYPE_MOUSE_WHEEL;
    e.e.mouse_wheel.dx = dx;
    e.e.mouse_wheel.dy = dy;
    push_event(&e);
}

class(event_dispatch_t, kobject_t)
{
    struct fifo_t *event_fifo;
};

class_impl(event_dispatch_t, kobject_t){

};

uint32_t event_dispatch_poll(kobject_t *obj)
{
    unsigned int len = fifo_len(dynamic_cast(event_dispatch_t)(obj)->event_fifo);

    if (len)
        return 1;
    return 0;
}

constructor(event_dispatch_t)
{
    this->event_fifo = fifo_alloc(sizeof(struct event_t) * 128);
    dynamic_cast(kobject_t)(this)->poll = event_dispatch_poll;
}

static event_dispatch_t *dispatch = NULL;

void push_event(struct event_t *e)
{
    if (dispatch)
    {
        fifo_put(dispatch->event_fifo, (unsigned char *)e, sizeof(struct event_t));
        object_signal(dynamic_cast(kobject_t)(dispatch), 1, 0);
    }
}

int sys_event_create()
{
    if (!dispatch)
    {
        dispatch = new (event_dispatch_t);
    }

    return slot_alloc_install(process_self(), dispatch);
}

int sys_event_read(struct event_t *e)
{
    if (dispatch)
    {
        struct fifo_t *f = dispatch->event_fifo;
        int len = fifo_len(f);
        if (len)
            fifo_get(f, (unsigned char *)e, sizeof(struct event_t));

        return len / sizeof(struct event_t);
    }

    return -1;
}