#include <core/event.h>
#include <core/class.h>
#include <core/kobject.h>
#include <task.h>
#include <log.h>
#include <fifo.h>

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
    this->event_fifo = fifo_alloc(sizeof(struct input_event_t) * 128);
    dynamic_cast(kobject_t)(this)->poll = event_dispatch_poll;
}

static event_dispatch_t *dispatch = NULL;

void push_event(struct input_event_t *e)
{
    if (dispatch)
    {
        fifo_put(dispatch->event_fifo, (unsigned char *)e, sizeof(struct input_event_t));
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

int sys_event_read(struct input_event_t *e)
{
    if (dispatch)
    {
        struct fifo_t *f = dispatch->event_fifo;
        int len = fifo_len(f);
        if (len)
            fifo_get(f, (unsigned char *)e, sizeof(struct input_event_t));

        return len / sizeof(struct input_event_t);
    }

    return -1;
}