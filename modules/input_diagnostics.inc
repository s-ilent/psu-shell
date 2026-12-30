/* Existing diagnostics remain in the shared log owner. */
#ifndef HOST_TEST
static void mc_start_report(const char* backend, const char* reason, u32 code)
{
    char line[256], *p = line;
    const char* end = line + sizeof(line) - 3;
    p = put(p, end, "controller backend=");
    p = put(p, end, backend);
    p = put(p, end, " reason=");
    p = put(p, end, reason);
    p = put(p, end, " win32=");
    p = dec(p, end, code);
    emit("input", line, p, sizeof(line));
}
#include "controller_direct.h"
#endif
static void input_log_event(const InputEvent* e, void* ctx)
{
    char line[128], *p = line;
    const char* end = line + sizeof(line) - 3;
    (void)ctx;
    if (e->event == INPUT_STATE)
        return;
    p = put(p, end, "input lifecycle event=");
    p = dec(p, end, e->event);
    p = put(p, end, " kind=");
    p = dec(p, end, e->kind);
    p = put(p, end, " result=");
    p = hex(p, end, (u32)e->result);
    emit("input", line, p, sizeof(line));
}
