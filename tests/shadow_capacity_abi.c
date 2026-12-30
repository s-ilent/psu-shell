#define CINTERFACE
#include <stddef.h>
#include <d3d9.h>
#include "../research/aoti-offline/shadow_capacity.h"
#define SLOT(t, m, i) _Static_assert(offsetof(t##Vtbl, m) == (i) * sizeof(void*), #m)
_Static_assert(sizeof(void*) == 4, "x86 ABI");
_Static_assert(sizeof(ScCaps) == sizeof(D3DCAPS9), "caps size");
_Static_assert(offsetof(ScCaps, max_width) == offsetof(D3DCAPS9, MaxTextureWidth), "caps width");
_Static_assert(offsetof(ScCaps, max_height) == offsetof(D3DCAPS9, MaxTextureHeight), "caps height");
_Static_assert(sizeof(ScDesc) == sizeof(D3DSURFACE_DESC), "surface desc");
_Static_assert(offsetof(ScDesc, width) == offsetof(D3DSURFACE_DESC, Width), "desc width");
_Static_assert(offsetof(ScDesc, height) == offsetof(D3DSURFACE_DESC, Height), "desc height");
_Static_assert(sizeof(ScVertex) == 20, "border vertex");
SLOT(IDirect3DDevice9, GetDeviceCaps, 7);
SLOT(IDirect3DDevice9, CreateTexture, 23);
SLOT(IDirect3DDevice9, CreateDepthStencilSurface, 29);
SLOT(IDirect3DTexture9, GetLevelDesc, 17);
SLOT(IDirect3DTexture9, GetSurfaceLevel, 18);
SLOT(IDirect3DSurface9, GetDesc, 12);
SLOT(IUnknown, Release, 2);
ScResult sc_compile(void* device, ScSlots slots, sc_u32 requested)
{
    return sc_replace_pair(device, slots, requested);
}
