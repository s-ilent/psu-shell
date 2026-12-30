#ifndef PSU_CONTROLLER_DIRECT_H
#define PSU_CONTROLLER_DIRECT_H

struct CaConfig;
struct CaProfiles;

/* Startup handoff only: borrow the module handle and immutable startup
   configuration. The controller performs no SDL work under loader lock.
   Focus and diagnostic callbacks remain owned by the existing services. */
void controller_bind(void* module, const struct CaConfig* config, const struct CaProfiles* profiles,
                     int (*focus)(void*), void (*report)(const char*, const char*, unsigned long));

/* Original native cdecl entry points, registered by the checked input installer. */
void __cdecl hook_input_pad_init(void);
void __cdecl hook_input_pad_update(void);
void __cdecl hook_input_pad_shutdown(void);
void __cdecl hook_input_pad_rumble_start(unsigned long slot, int magnitude);
void __cdecl hook_input_pad_rumble_stop(unsigned long slot);

#endif
