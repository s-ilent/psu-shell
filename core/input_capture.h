#ifndef PSU_INPUT_CAPTURE_H
#define PSU_INPUT_CAPTURE_H
/* Only a successfully rendered interactive native frame grants a short lease.
   Time arithmetic uses the wrapping Win32 millisecond clock. */
#define PSU_CAPTURE_LEASE_MS 250u
typedef struct
{
    unsigned stamp;
    int ready;
} PsuCaptureLease;
static void psu_capture_reset(PsuCaptureLease* l)
{
    l->ready = 0;
}
static void psu_capture_publish(PsuCaptureLease* l, unsigned now)
{
    l->stamp = now;
    l->ready = 1;
}
static int psu_capture_active(PsuCaptureLease* l, unsigned now, int focused, int ctrl)
{
    if (!focused || now - l->stamp >= PSU_CAPTURE_LEASE_MS)
        psu_capture_reset(l);
    return l->ready && ctrl;
}
/* Verified native DIMOUSESTATE2: 3 LONG deltas, 8 BYTE buttons, 20 bytes.
   Always drain native GetDeviceState. Never rewrite failed or other-size reads.
   After capture ends, suppress only the buttons actually held in the
   last captured sample, independently until released. */
typedef struct
{
    unsigned wait_neutral;
} PsuMouseCapture;
static void psu_mouse_capture(PsuMouseCapture* g, int capture, int result, unsigned size, void* buffer)
{
    unsigned i, down = 0;
    unsigned char* b = (unsigned char*)buffer;
    if (result || size != 20 || !b)
        return;
    for (i = 0; i < 8; i++)
        if (b[12 + i] & 0x80)
            down |= 1u << i;
    if (capture)
    {
        g->wait_neutral = down;
        for (i = 0; i < 20; i++)
            b[i] = 0;
        return;
    }
    g->wait_neutral &= down;
    for (i = 0; i < 8; i++)
        if (g->wait_neutral & (1u << i))
            b[12 + i] = 0;
}
#endif
