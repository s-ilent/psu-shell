#include "../core/scene_camera.h"
/* The native slot list is authoritative; no captured object survives a
   destruction or address reuse. TJointCamera is the field camera base,
   while the plain TCamera must equal the scene-data camera global. */
static int scene_camera_owner(const u32* core)
{
    const u32* p = *(const u32* volatile*)PSU_SCENE_SLOT_ZERO;
    const u32* script = *(const u32* volatile*)PSU_SCENE_SCRIPT_CAMERA;
    u32 i;
    if (!core || core[0] != PSU_RADAR_CAMERA_CORE_VTABLE)
        return 0;
    for (i = 0; p && i < 64; i++, p = (const u32*)p[2])
    {
        if (p[3] != 0)
            return 0;
        if (p[1] == (u32)core)
            return p[0] == PSU_SCENE_JOINT_VTABLE || (p == script && p[0] == PSU_RADAR_CAMERA_WRAPPER_VTABLE);
    }
    return 0;
}
static const u32* __cdecl scene_camera_parameters(u32* copy, const u32* core, const u32* params, const u32* normalized)
{
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    int aspect = scene_camera_aspect_requested() && w == display_width && h == display_height;
    if (!scene_camera_requested() || !scene_camera_owner(core) || params != core + 0xe8 / 4 || normalized != core + 0x120 / 4 || normalized[0] ||
        normalized[1] || normalized[2] != 0x3f800000 || normalized[3] != 0x3f800000)
        return params;
    if (scene_projection_adjust(copy, params, w, h, *(volatile u32*)PSU_SCENE_WIDE_FLAG != 0, scene_fov_percent,
                                aspect))
        return copy;
    return params;
}
static void __cdecl scene_camera_cone(const float* matrix, float* sine, float* cosine)
{
    scene_projection_cone(matrix, sine, cosine);
}
/* Native builder receives EDI=params, ESI=normalized transform, and three
   cdecl output pointers. Preserve EDI and native stack arguments; use an
   independent stack copy, then correct the cone only for adjusted input. */
static __declspec(naked) void hook_scene_projection(void)
{
    __asm {
    push edi
    sub esp,48
    mov eax,esp
    push esi
    push edi
    push ebx
    push eax
    call scene_camera_parameters
    add esp,16
    mov edi,eax
    push dword ptr [esp+64]
    push dword ptr [esp+64]
    push dword ptr [esp+64]
    mov eax,PSU_SCENE_PROJECTION_BUILDER
    call eax
    add esp,12
    lea ecx,[esp]
    cmp edi,ecx
    jne scene_projection_done
    push dword ptr [esp+64]
    push dword ptr [esp+64]
    push dword ptr [esp+64]
    call scene_camera_cone
    add esp,12
scene_projection_done:
    add esp,48
    pop edi
    ret
    }
}
/* Rebuild only the copied projection from authored parameters, never view
   or dirty state. Keep the native copy clean of scene-only changes until
   the new owner is registered and the normal scheduler rebuilds it. */
static __declspec(naked) void __cdecl scene_camera_native_projection(u32* core)
{
    __asm {
    push esi
    push edi
    mov eax,[esp+12]
    lea esi,[eax+0x120]
    lea edi,[eax+0xe8]
    lea ecx,[eax+0x11c]
    push ecx
    lea ecx,[eax+0x118]
    push ecx
    lea ecx,[eax+0x90]
    push ecx
    mov eax,PSU_SCENE_PROJECTION_BUILDER
    call eax
    add esp,12
    pop edi
    pop esi
    ret
    }
}
static void __cdecl scene_camera_copy_dirty(u32* dst, const u32* src, u32 dirty)
{
    dst[0x130 / 4] = dirty;
    if (scene_camera_requested() && dst != src && scene_camera_owner(src))
    {
        /* A copy may precede slot publication. Native cache now, then
           re-evaluate its own identity on the next native refresh. */
        union
        {
            u32 u;
            float f;
        } a, n, f;
        a.u = dst[0xf0 / 4];
        n.u = dst[0xf4 / 4];
        f.u = dst[0xf8 / 4];
        if (dst[0xec / 4] > 0 && dst[0xec / 4] < 32768 && a.f >= .125f && a.f <= 8.0f && n.f > 0 && f.f > n.f &&
            f.f <= 1.0e9f)
            scene_camera_native_projection(dst);
        dst[0x130 / 4] = dirty | 2u;
    }
}
/* Replaces only MOV [EAX+130h],EDX at the copy tail. */
static __declspec(naked) void hook_scene_copy_dirty(void)
{
    __asm {
    pushfd
    pushad
    push edx
    push ebx
    push eax
    call scene_camera_copy_dirty
    add esp,12
    popad
    popfd
    ret
    }
}
static void __cdecl scene_camera_publish_dirty(u32* wrapper)
{
    if (scene_camera_requested() && wrapper[1])
        ((u32*)wrapper[1])[0x130 / 4] |= 2u;
}
/* Preserve original publication and flags. At prepared neutral stock settings
   do not force a dirty projection or rebuild native copies. */
static __declspec(naked) void hook_scene_publish(void)
{
    __asm {
    mov dword ptr [esi*4+PSU_SCENE_SLOT_ZERO],ebx
    pushfd
    test esi,esi
    jne scene_pub_done
    pushad
    push ebx
    call scene_camera_publish_dirty
    add esp,4
    popad
scene_pub_done:
    popfd
    ret
    }
}
