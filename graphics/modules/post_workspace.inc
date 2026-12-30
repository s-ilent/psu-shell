#ifndef PSU_POST_WORKSPACE_INC
#define PSU_POST_WORKSPACE_INC
/* Shared render-thread transient colour targets. Include after graphics_scene_msaa.inc.
 * Borrowed pairs are distinct until scope end; contents are undefined on acquire.
 * Native, depth and multisample surfaces are outside this owner's contract. */
#include "post_lifetime.h"
#define PW_SLOTS 32
#define PW_DEFAULT_BUDGET_KIB (192u*1024u)
#define PW_BLOOM 1u
#define PW_GRADE 2u
#define PW_DOF 3u
#define PW_GLARE 4u
typedef struct
{
    void *tex, *surf;
    u32 w, h, format, owner, last_frame;
} PWSlot;
static PWSlot pw_slots[PW_SLOTS];
static void* pw_device;
static u32 pw_poisoned, pw_active;
static u32 pw_allocations, pw_reuses, pw_evictions, pw_failures;
static u32 pw_live_kib, pw_cached_kib, pw_peak_live_kib, pw_peak_cached_kib;
static u32 pw_budget_kib=PW_DEFAULT_BUDGET_KIB, pw_budget_evictions;
static u32 pw_graph_logical_kib[PW_GLARE+1], pw_graph_reserved_kib[PW_GLARE+1];
static u32 pw_size_kib(u32 w,u32 h,u32 format)
{
    return pwl_kib(w,h,format);
}
static void pw_new_frame(void)
{
    u32 i;
    for(i=0;i<=PW_GLARE;++i)pw_graph_logical_kib[i]=pw_graph_reserved_kib[i]=0;
    pw_peak_live_kib=pw_live_kib;
    pw_peak_cached_kib=pw_cached_kib;
}
static void pw_peak(void)
{
    if(pw_live_kib>pw_peak_live_kib) pw_peak_live_kib=pw_live_kib;
    if(pw_cached_kib>pw_peak_cached_kib) pw_peak_cached_kib=pw_cached_kib;
}
static void pw_drop(PWSlot* s)
{
    u32 kib=pw_size_kib(s->w,s->h,s->format);
    pw_cached_kib-=kib;
    if(s->owner) pw_live_kib-=kib;
    ms_release(&s->surf);
    ms_release(&s->tex);
    s->w = s->h = s->format = s->owner = s->last_frame = 0;
}
static void pw_free(void)
{
    u32 i;
    for (i = 0; i < PW_SLOTS; ++i)
        pw_drop(&pw_slots[i]);
    pw_device = 0;
    pw_poisoned = pw_active = 0;
    pw_live_kib=pw_cached_kib=pw_peak_live_kib=pw_peak_cached_kib=0;
    pw_new_frame();
}
static int pw_begin(void* d, u32 owner)
{
    if (!d || !owner || owner > PW_GLARE || pw_poisoned || (pw_device && pw_device != d) ||
        (pw_active & (1u << owner)))
        return 0;
    pw_device = d;
    pw_active |= 1u << owner;
    return 1;
}
static void pw_end(u32 owner, int restored)
{
    u32 i;
    if (!owner || owner > PW_GLARE || !(pw_active & (1u << owner)))
        return;
    /* A failed restore may leave a scratch surface bound. Quarantine the
       entire workspace until device retirement/reset. */
    if (!restored || pw_poisoned)
    {
        pw_poisoned = 1;
        return;
    }
    for (i = 0; i < PW_SLOTS; ++i)
        if (pw_slots[i].owner == owner)
        {
            pw_live_kib-=pw_size_kib(pw_slots[i].w,pw_slots[i].h,pw_slots[i].format);
            pw_slots[i].owner = 0;
            pw_slots[i].last_frame = g_frames;
        }
    pw_active &= ~(1u << owner);
}
static int pw_acquire(void* d, u32 owner, u32 w, u32 h, u32 format, void** tex, void** surf)
{
    u32 i, age, oldest_age = 0, kib=pw_size_kib(w,h,format);
    PWSlot *empty = 0, *oldest = 0, *s;
    GDesc desc;
    if (!tex || !surf)
        return 0;
    *tex = *surf = 0;
    if (!d || d != pw_device || !owner || owner > PW_GLARE || !(pw_active & (1u << owner)) ||
        pw_poisoned || !kib)
        return 0;
    for (i = 0; i < PW_SLOTS; ++i)
    {
        s = &pw_slots[i];
        if (s->owner)
            continue;
        if (s->tex && s->w == w && s->h == h && s->format == format)
        {
            s->owner = owner;
            *tex = s->tex;
            *surf = s->surf;
            pw_live_kib+=kib;
            pw_peak();
            ++pw_reuses;
            return 1;
        }
        if (!s->tex)
        {
            if (!empty)
                empty = s;
            continue;
        }
        age = g_frames - s->last_frame;
        if (!oldest || age > oldest_age)
        {
            oldest = s;
            oldest_age = age;
        }
    }
    s = empty ? empty : oldest;
    if (!s)
        goto fail;
    if (s->tex)
    {
        pw_drop(s);
        ++pw_evictions;
    }
    if (GM(d, 23, Gtex_create)(d, w, h, 1, 1, format, 0, &s->tex, 0) < 0 || !s->tex ||
        GM(s->tex, 18, Gobj)(s->tex, 0, &s->surf) < 0 || !s->surf ||
        !ms_desc(s->surf, &desc) || desc.w != w || desc.h != h || desc.format != format || desc.ms)
    {
        pw_drop(s);
        goto fail;
    }
    s->w = w;
    s->h = h;
    s->format = format;
    s->owner = owner;
    *tex = s->tex;
    *surf = s->surf;
    pw_live_kib+=kib; pw_cached_kib+=kib;
    pw_peak();
    ++pw_allocations;
    return 1;
fail:
    ++pw_failures;
    return 0;
}
/* Reserve all physical pairs before modifying native state. Aliased logical
 * names never release references independently; the owner holds the entire
 * physical set through restoration, including on a failed draw. */
static int pw_acquire_graph(void* d,u32 owner,const PWLife* p,u32 n,void** tex,void** surf)
{
    void *t[PWL_IDS],*s[PWL_IDS];
    u32 i;
    if(!p||!tex||!surf||!n||n>PWL_IDS||!p->count||p->count>PWL_IDS||(p->used>>n))return 0;
    for(i=0;i<n;++i)if(p->slot[i]!=PWL_NONE&&p->slot[i]>=p->count)return 0;
    for(i=0;i<p->count;++i) {
        PWLDesc v=p->physical[i];
        if(!pw_acquire(d,owner,v.w,v.h,v.format,&t[i],&s[i]))return 0;
    }
    for(i=0;i<n;++i) {
        tex[i]=p->slot[i]==PWL_NONE?0:t[p->slot[i]];
        surf[i]=p->slot[i]==PWL_NONE?0:s[p->slot[i]];
    }
    pw_graph_logical_kib[owner]=p->logical_kib;
    pw_graph_reserved_kib[owner]=p->reserved_kib;
    return 1;
}
/* Exceptional preflight pressure recovery. Drop only idle pairs, never
 * active leases or quarantined resources. Merely ending an owner lease
 * would otherwise keep its memory resident during a reduced-graph retry. */
static void pw_discard_idle(void)
{
    u32 i;
    if(pw_poisoned)return;
    for(i=0;i<PW_SLOTS;++i)if(pw_slots[i].tex&&!pw_slots[i].owner) {
        pw_drop(&pw_slots[i]);++pw_evictions;
    }
}
/* Call after native state restoration. Age arithmetic handles frame wrap. */
static void pw_trim(void)
{
    u32 i;
    if (pw_poisoned)
        return;
    for (i = 0; i < PW_SLOTS; ++i)
        if (pw_slots[i].tex && !pw_slots[i].owner && g_frames - pw_slots[i].last_frame > 120u)
        {
            pw_drop(&pw_slots[i]);
            ++pw_evictions;
        }
}
/* Soft retained-cache limit, applied only at scene end. Active leases can
 * exceed it; never evict active resources or force a mid-graph allocation. */
static void pw_budget_trim(void)
{
    if(pw_poisoned)return;
    while(pw_cached_kib>pw_budget_kib) {
        PWSlot* victim=0;
        u32 i,best_age=0,best_kib=0;
        for(i=0;i<PW_SLOTS;++i) {
            PWSlot* s=&pw_slots[i];u32 age,kib;
            if(!s->tex||s->owner)continue;
            age=g_frames-s->last_frame;kib=pw_size_kib(s->w,s->h,s->format);
            if(!victim||age>best_age||(age==best_age&&kib>best_kib)) {
                victim=s;best_age=age;best_kib=kib;
            }
        }
        if(!victim)break;
        pw_drop(victim);++pw_evictions;++pw_budget_evictions;
    }
}
#endif
