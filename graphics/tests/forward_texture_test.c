#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;typedef int32_t GHR;
#define WIN
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef u32(*GU0)(void*);
typedef GHR(*GUPrivateSet)(void*,const void*,const void*,u32,u32),(*GUPrivateGet)(void*,const void*,void*,u32*),(*GUPrivateFree)(void*,const void*),(*Gobj)(void*,u32,void**);
typedef struct{u32 format,type,usage,pool,ms,quality,w,h;}GDesc;
static void *dt[65],*tt[18],**dev=dt,*render_device=&dev;
static u32 render_generation=1,render_ready=1,g_multithread,rp_forward_pending,rp_geom_pending,rp_count=3;
static u32 dn_fault;
static struct {u32 forward,material,texture_guarded,replay_skip;} rp_draw[3];
static unsigned thread_ok=1,feature=1,owner_ok=1,fail_free,fail_set,fail_get,drains,logs;
static int feature_enabled(u32 f){return f==1&&feature;}
#define FEATURE_LIVE_GRAPHICS_TEST 1
static int gp_active(void*d){return d==render_device;}
static int mt_tracking(void){return thread_ok;}
static int gu_owner(void*t,void*d){return owner_ok&&d==render_device&&t;}
static void ms_release(void**p){*p=0;}
static u32 rp_diffuse_textures(u32 kind){return kind;}
static int rp_native_material(u32 kind){return kind>=8;}
static void g_msg(const char*s){assert(s);logs++;}
#include "forward_texture_policy.inc"
/* Test the resource's real GetType separately from its level's surface descriptor. */
typedef struct{void**vt;GDesc desc;u32 type;FWTextureTag tag;u32 bytes;} Tex;
static Tex textures[3];static void *slots[3];
static GHR desc(void*t,u32 level,GDesc*out){assert(!level);*out=((Tex*)t)->desc;return 0;}
static u32 type(void*t){return ((Tex*)t)->type;}
static GHR tagset(void*t,const void*g,const void*p,u32 n,u32 flags){assert(g&&n==sizeof(FWTextureTag)&&!flags);if(fail_set)return -1;Tex*x=t;memcpy(&x->tag,p,n);x->bytes=n;return 0;}
static GHR tagget(void*t,const void*g,void*p,u32*n){Tex*x=t;assert(g);if(fail_get||!x->bytes||*n<x->bytes)return -1;memcpy(p,&x->tag,x->bytes);*n=x->bytes;return 0;}
static GHR tagfree(void*t,const void*g){Tex*x=t;assert(g&&!rp_forward_pending);if(fail_free)return -1;x->bytes=0;return 0;}
static GHR gettex(void*d,u32 i,void**out){assert(d==render_device&&i<3);*out=slots[i];return 0;}
static void fw_barrier(void*d){assert(d==render_device&&(rp_forward_pending||rp_geom_pending));drains++;rp_forward_pending=rp_geom_pending=0;for(u32 i=0;i<rp_count;i++)if(rp_draw[i].forward==1)rp_draw[i].forward=3;}
#include "graphics_forward_texture.inc"
int main(void){dt[64]=gettex;tt[4]=tagset;tt[5]=tagget;tt[6]=tagfree;tt[10]=type;tt[17]=desc;unsigned checks=0;
for(u32 t=0;t<8;t++)for(u32 u=0;u<16;u++)for(u32 p=0;p<5;p++)for(u32 w=0;w<2;w++)for(u32 h=0;h<2;h++){assert(fw_texture_desc(t,u,p,w,h)==(t==3&&!u&&p==1&&w&&h));checks++;}
for(u32 c=0;c<8;c++)for(u32 t=0;t<8;t++){u32 exp=c>3?0:1|((c==1||c==3)?2:0)|(t?4:0);assert(fw_lit_texture_mask(c,t)==exp);checks++;}
for(u32 i=0;i<3;i++){textures[i]=(Tex){tt,{21,1,0,1,0,0,256,256},3,{0},0};slots[i]=&textures[i];}
assert(fw_texture_slots(render_device,0)&&!fw_texture_slots(render_device,1));
assert(fw_texture_publish(render_device,&textures[0])&&fw_texture_slots(render_device,1)&&!fw_texture_slots(render_device,3));
textures[1].desc.usage=0x200;assert(!fw_texture_publish(render_device,&textures[1]));textures[1].desc.usage=0;textures[1].type=1;assert(!fw_texture_publish(render_device,&textures[1]));textures[1].type=3;assert(fw_texture_publish(render_device,&textures[1]));assert(fw_texture_slots(render_device,3));
render_generation++;assert(!fw_texture_slots(render_device,3));assert(fw_texture_publish(render_device,&textures[0])&&fw_texture_publish(render_device,&textures[1]));
rp_draw[0].forward=1;rp_draw[0].material=1;rp_draw[1].forward=1;rp_draw[1].material=0;rp_draw[2].forward=3;rp_draw[2].material=1;rp_forward_pending=2;rp_draw[2].texture_guarded=1;
fw_texture_before_write(&textures[0],0x10);assert(rp_forward_pending==2&&!drains&&fw_texture_slots(render_device,3));
fw_texture_before_write(&textures[0],0);assert(drains==1&&!rp_forward_pending&&rp_draw[0].forward==2&&rp_draw[1].forward==3&&rp_draw[2].forward==2&&rp_draw[2].replay_skip&&!fw_texture_slots(render_device,3)&&fw_texture_slots(render_device,2));
fail_free=1;fw_texture_before_write(&textures[1],0);assert(fw_tex_fault&&logs==1&&!fw_texture_slots(render_device,2));fail_free=0;fw_tex_fault=0;
thread_ok=0;rp_forward_pending=1;fw_texture_before_write(&textures[1],0);assert(fw_tex_fault&&fw_tex_cross_thread==1&&rp_forward_pending==1&&drains==1);thread_ok=1;rp_forward_pending=0;fw_tex_fault=0;
fail_set=1;assert(!fw_texture_publish(render_device,&textures[2]));fail_set=0;owner_ok=0;assert(!fw_texture_publish(render_device,&textures[2]));owner_ok=1;assert(fw_texture_publish(render_device,&textures[2]));fail_get=1;assert(!fw_texture_slots(render_device,4));fail_get=0;assert(fw_texture_slots(render_device,4));
/* Ordinary retained geometry, with no withheld native colour. */
assert(fw_texture_publish(render_device,&textures[0]));
rp_draw[0].forward=0;rp_draw[0].texture_guarded=1;rp_draw[0].replay_skip=0;
rp_geom_pending=1;rp_forward_pending=0;dn_fault=0;
fw_texture_before_write(&textures[0],0);
assert(drains==2&&!rp_geom_pending&&!rp_draw[0].forward&&rp_draw[0].replay_skip);
thread_ok=0;dn_fault=0;fw_tex_fault=0;
fw_texture_before_write(&textures[2],0);
assert(dn_fault&&fw_tex_fault&&fw_tex_cross_thread==2&&drains==2);
printf("%u policy checks; real helper provenance, ownership, generation, read-only lock, pre-write drain, replay exclusion, revocation failure and wrong-thread gate PASS\n",checks);}
