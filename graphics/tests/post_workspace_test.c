/* Real workspace owner, with a small reference-counted render-target mock. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned u32;
typedef int GHR;
typedef void* HANDLE;
#define WIN
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef GHR (*Gtex_create)(void*,u32,u32,u32,u32,u32,u32,void**,HANDLE*);
typedef GHR (*Gobj)(void*,u32,void**);
typedef struct { u32 w,h,format,ms; } GDesc;
typedef struct Obj { void** vt; GDesc desc; unsigned refs; struct Obj* surface; } Obj;
static void *dv[24],*tv[19];
static Obj device={dv,{0},1,0}, second={dv,{0},1,0};
static u32 g_frames=1,alive,fail_create,fail_surface,bad_desc;
static Obj* make(GDesc d)
{
    Obj* o=calloc(1,sizeof(*o)); assert(o); o->vt=tv; o->desc=d; o->refs=1; ++alive; return o;
}
static void release(Obj* o)
{
    assert(o&&o->refs); if(--o->refs) return;
    if(o->surface) release(o->surface);
    --alive; free(o);
}
static void ms_release(void** p) { if(*p) release(*p); *p=0; }
static int ms_desc(void* p,GDesc* d) { if(!p) return 0; *d=((Obj*)p)->desc; return 1; }
static GHR create(void* d,u32 w,u32 h,u32 l,u32 u,u32 f,u32 p,void** out,HANDLE* sh)
{
    (void)d; assert(l==1&&u==1&&!p&&!sh); *out=0;
    if(fail_create && !--fail_create) return -1;
    Obj* t=make((GDesc){w,h,f,0}); t->surface=make((GDesc){w,h,f,bad_desc}); *out=t; return 0;
}
static GHR surface(void* p,u32 i,void** out)
{
    Obj* o=p; assert(i==0&&o->surface); *out=0;
    if(fail_surface) return -1;
    ++o->surface->refs; *out=o->surface; return 0;
}
#include "../modules/post_workspace.inc"
int main(void)
{
    void *a,*as,*b,*bs,*c,*cs;
    dv[23]=create; tv[18]=surface;
    assert(pw_size_kib(1920,1080,113)==16200u);
    assert(pw_size_kib(1920,1080,21)==8100u);
    assert(pw_size_kib(1,1,21)==1u&&!pw_size_kib(16385,1,21)&&!pw_size_kib(1,1,75));
    assert(pw_begin(&device,PW_DOF)&&!pw_begin(&device,PW_DOF)&&!pw_begin(&second,PW_BLOOM));
    assert(pw_acquire(&device,PW_DOF,1920,1080,113,&a,&as));
    assert(pw_live_kib==16200&&pw_cached_kib==16200&&alive==2);
    assert(pw_begin(&device,PW_GLARE)&&pw_acquire(&device,PW_GLARE,1920,1080,113,&b,&bs));
    assert(a!=b&&as!=bs&&pw_live_kib==32400&&pw_peak_live_kib==32400&&alive==4);
    pw_end(PW_DOF,1); assert(pw_live_kib==16200&&pw_cached_kib==32400);
    assert(pw_begin(&device,PW_BLOOM)&&pw_acquire(&device,PW_BLOOM,1920,1080,113,&c,&cs));
    assert(c==a&&cs==as&&pw_reuses==1&&pw_allocations==2);
    assert(pw_acquire(&device,PW_BLOOM,1920,1080,21,&c,&cs)&&c!=a&&c!=b);
    assert(pw_peak_cached_kib==40500&&pw_peak_live_kib==40500&&alive==6);
    pw_end(PW_BLOOM,1); pw_end(PW_GLARE,1); assert(!pw_live_kib&&!pw_active);
    pw_new_frame(); assert(!pw_peak_live_kib&&pw_peak_cached_kib==40500);
    assert(pw_begin(&device,PW_GRADE));
    fail_create=1; assert(!pw_acquire(&device,PW_GRADE,10,10,36,&c,&cs)); fail_create=0;
    fail_surface=1; assert(!pw_acquire(&device,PW_GRADE,10,10,36,&c,&cs)); fail_surface=0;
    bad_desc=1; assert(!pw_acquire(&device,PW_GRADE,10,10,36,&c,&cs)); bad_desc=0;
    assert(alive==6&&pw_failures==3&&pw_cached_kib==40500&&!pw_live_kib);
    pw_end(PW_GRADE,1);
    g_frames=122; pw_trim(); assert(!alive&&!pw_cached_kib&&pw_evictions==3);
    assert(pw_begin(&device,PW_DOF));
    for(u32 i=0;i<PW_SLOTS;++i) assert(pw_acquire(&device,PW_DOF,i+1,1,21,&c,&cs));
    assert(pw_live_kib==PW_SLOTS&&alive==2*PW_SLOTS);
    assert(!pw_acquire(&device,PW_DOF,33,1,21,&c,&cs)&&pw_failures==4);
    pw_end(PW_DOF,1); assert(!pw_live_kib);
    assert(pw_begin(&device,PW_BLOOM)&&pw_acquire(&device,PW_BLOOM,33,1,21,&c,&cs));
    assert(pw_evictions==4&&pw_cached_kib==PW_SLOTS&&pw_live_kib==1);
    pw_end(PW_BLOOM,0); pw_end(PW_BLOOM,1);
    assert(pw_poisoned&&pw_live_kib==1&&!pw_begin(&device,PW_GLARE));
    g_frames+=1000; pw_trim(); assert(alive==2*PW_SLOTS);
    pw_free(); assert(!alive&&!pw_device&&!pw_active&&!pw_poisoned&&!pw_live_kib&&!pw_cached_kib);
    assert(pw_begin(&second,PW_DOF)&&pw_acquire(&second,PW_DOF,1,1,36,&c,&cs));
    pw_end(PW_DOF,1); pw_free(); assert(!alive);
    /* Budget is enforced at scene end, never against a live graph. */
    pw_budget_kib=10;
    assert(pw_begin(&device,PW_DOF)&&pw_acquire(&device,PW_DOF,64,64,113,&a,&as));
    assert(pw_live_kib==32);pw_budget_trim();assert(pw_cached_kib==32&&alive==2);
    pw_end(PW_DOF,1);pw_budget_trim();assert(!alive&&!pw_cached_kib&&pw_budget_evictions==1);
    pw_budget_kib=PW_DEFAULT_BUDGET_KIB;
    {PWLife life;void *tx[5],*sf[5];pwl_init(&life,1u,16u);
     for(u32 i=1;i<=3;++i)assert(pwl_desc(&life,i,64,64,113));
     assert(pwl_pass(&life,1u,2u,0)&&pwl_pass(&life,2u,4u,0)&&pwl_pass(&life,4u,8u,0)&&
            pwl_pass(&life,8u,16u,0)&&pwl_finish(&life));
     assert(life.count==2&&life.logical_kib==96&&life.reserved_kib==64);
     assert(pw_begin(&device,PW_DOF));fail_create=2;
     assert(!pw_acquire_graph(&device,PW_DOF,&life,5,tx,sf)&&pw_live_kib==32&&alive==2);
     pw_end(PW_DOF,1);assert(!pw_live_kib&&!pw_active);pw_free();assert(!alive);
     assert(pw_begin(&device,PW_DOF)&&pw_acquire_graph(&device,PW_DOF,&life,5,tx,sf));
     assert(tx[1]==tx[3]&&sf[1]==sf[3]&&tx[1]!=tx[2]&&sf[1]!=sf[2]);
     assert(!tx[0]&&!tx[4]&&pw_graph_reserved_kib[PW_DOF]==64&&pw_live_kib==64&&alive==4);
     pw_end(PW_DOF,1);assert(!pw_live_kib&&alive==4);pw_free();assert(!alive);}
    /* Optional grade/preview retries must actually retire cached memory,
       without dropping a concurrently held authored-glow pair. */
    assert(pw_begin(&device,PW_GLARE)&&pw_acquire(&device,PW_GLARE,64,64,113,&a,&as));
    assert(pw_begin(&device,PW_GRADE)&&pw_acquire(&device,PW_GRADE,128,128,21,&b,&bs));
    pw_end(PW_GRADE,1);assert(alive==4&&pw_cached_kib==96&&pw_live_kib==32);
    pw_discard_idle();assert(alive==2&&pw_cached_kib==32&&pw_live_kib==32&&pw_active==(1u<<PW_GLARE));
    assert(pw_begin(&device,PW_BLOOM)&&pw_acquire(&device,PW_BLOOM,64,64,113,&c,&cs)&&c!=a&&cs!=as);
    pw_end(PW_BLOOM,1);pw_end(PW_GLARE,0);
    pw_discard_idle();assert(pw_poisoned&&alive==4&&pw_live_kib==32);
    pw_free();assert(!alive&&!pw_cached_kib);
    puts("PASS workspace: exact-format reuse, overlap, peak accounting, partial failures, eviction, quarantine, device retirement");
}
