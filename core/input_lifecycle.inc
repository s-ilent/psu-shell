/* Observer-only input boundary. No retained COM references or input bytes.
   Registration before first factory attempt, native caller thread only. */
#include "input_lifecycle.h"
#ifndef PSU_INPUT_LINKAGE
#define PSU_INPUT_LINKAGE static
#endif
static struct
{
    InputObserver callback;
    void* context;
} input_observers[8];
static u32 input_observer_count;
static int input_frozen, input_dispatching;
PSU_INPUT_LINKAGE int input_subscribe(InputObserver cb, void* context)
{
    u32 i;
    if (!cb || input_frozen || input_observer_count == COUNT(input_observers))
        return 0;
    for (i = 0; i < input_observer_count; i++)
        if (input_observers[i].callback == cb && input_observers[i].context == context)
            return 0;
    input_observers[input_observer_count].callback = cb;
    input_observers[input_observer_count++].context = context;
    return 1;
}
static void input_notify(u32 event, u32 kind, void* object, const void* data, u32 size, int result)
{
    InputEvent e;
    u32 i;
    input_frozen = 1;
    if (input_dispatching)
        return;
    e.event = event;
    e.kind = kind;
    e.object = object;
    e.data = data;
    e.size = size;
    e.result = result;
    input_dispatching = 1;
    for (i = 0; i < input_observer_count; i++)
        input_observers[i].callback(&e, input_observers[i].context);
    input_dispatching = 0;
}
