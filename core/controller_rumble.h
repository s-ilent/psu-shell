/* AOTI constant-force magnitude -> SDL two-motor amplitude. No direction
   or frequency information exists in the native command. */
#define CA_RUMBLE_LEASE 250u
#define CA_RUMBLE_REFRESH 100u
typedef struct
{
    u32 id, stamp;
    unsigned short amplitude;
} CaRumble;
static unsigned short ca_rumble_amplitude(int magnitude, u32 percent)
{
    u32 force = magnitude < 0 ? 0u - (u32)magnitude : (u32)magnitude;
    if (force > 10000u)
        force = 10000u;
    if (percent > 100u)
        percent = 100u;
    /* two steps to avoid overflowing x86 32-bit arithmetic */
    return (unsigned short)((((force * 65535u + 5000u) / 10000u) * percent + 50u) / 100u);
}
