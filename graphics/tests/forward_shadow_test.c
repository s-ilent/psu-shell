#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t u32;typedef int32_t GHR;
#define WIN
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef u32(*GU0)(void*);typedef GHR(*Gobj)(void*,u32,void**);
typedef struct{u32 format,type,usage,pool,ms,quality,w,h;}GDesc;
static void *dt[65],*tt[19],*st[3],**dev=dt;
typedef struct{void**vt;u32 refs,type,levels;GDesc desc;void*level;}O;
static O shadow,surface,other,asset;static void *native_texture,*native_alias,*native_surface,*rt,*slots[4];
#define FW_SHADOW_TEXTURE native_texture
#define FW_SHADOW_ALIAS native_alias
#define FW_SHADOW_SURFACE native_surface
#define FEATURE_LIVE_GRAPHICS_TEST 1
#define RP_NATIVE_N 8
static u32 g_frames=1,rp_count=2;
static struct {u32 forward,material;}rp_draw[2];
static int feature_enabled(u32 f){return f==1;}static int gu_owner(void*t,void*d){return t==&shadow&&d==&dev;}
static int rp_native_material(u32 kind){return kind>=8;}
static int fw_texture_lookup(void*t){return t==&asset;}
static u32 add(void*p){return ++((O*)p)->refs;}static u32 rel(void*p){O*o=p;assert(o->refs>1);return --o->refs;}
static void ms_release(void**p){if(*p){GM(*p,2,GU0)(*p);*p=0;}}
static u32 gettype(void*t){return ((O*)t)->type;}static u32 levels(void*t){return ((O*)t)->levels;}
static GHR desc(void*t,u32 i,GDesc*out){assert(!i);*out=((O*)t)->desc;return 0;}
static GHR getsurf(void*t,u32 i,void**out){assert(!i);*out=((O*)t)->level;if(*out)add(*out);return 0;}
static GHR getrt(void*d,u32 i,void**out){assert(d==&dev&&!i);*out=rt;if(*out)add(*out);return 0;}
static GHR gettex(void*d,u32 i,void**out){assert(d==&dev&&i<4);*out=slots[i];if(*out)add(*out);return 0;}
#include "graphics_forward_shadow.inc"
static void reset(void){fw_shadow_reset();assert(!shadow.refs||shadow.refs==1);assert(!surface.refs||surface.refs==1);shadow=(O){tt,1,3,1,{21,1,1,0,0,0,1024,1024},&surface};surface=(O){st,1};other=(O){st,1};asset=(O){tt,1,3,1};native_texture=native_alias=&shadow;native_surface=&surface;rt=&surface;slots[2]=&asset;slots[3]=&shadow;rp_draw[0].forward=3;rp_draw[0].material=RP_NATIVE_N;rp_draw[1].forward=3;rp_draw[1].material=5;}
static void start(void){fw_shadow_target(&dev,0x5d09a2,0,&surface,0);}
static void clear(void){fw_shadow_clear(&dev,0x5d09f8,3,0);}
static void detach(void){rt=&other;fw_shadow_target(&dev,0x5d0fc5,0,&other,0);}
static void finish(void){fw_shadow_depth(0x5d0ffc,0);}
int main(void){tt[1]=st[1]=add;tt[2]=st[2]=rel;tt[10]=gettype;tt[13]=levels;tt[17]=desc;tt[18]=getsurf;dt[38]=getrt;dt[64]=gettex;
reset();assert(!fw_shadow_slots(&dev,8));start();assert(rp_draw[0].forward==2&&rp_draw[1].forward==3&&!fw_shadow_slots(&dev,8));clear();assert(!fw_shadow_slots(&dev,8));detach();assert(!fw_shadow_slots(&dev,8));finish();assert(fw_shadow_slots(&dev,8)&&fw_shadow_slots(&dev,9)&&shadow.refs==2&&surface.refs==2);slots[2]=&other;assert(!fw_shadow_slots(&dev,8)&&fw_shadow_slots(&dev,9));slots[3]=&asset;assert(!fw_shadow_slots(&dev,9));slots[3]=&shadow;slots[2]=&shadow;assert(fw_shadow_slots(&dev,8));g_frames++;assert(!fw_shadow_slots(&dev,8));g_frames--;
for(int k=0;k<10;k++){reset();if(k==0)native_alias=&asset;if(k==1)shadow.desc.usage=0;if(k==2)shadow.level=&other;if(k==3)shadow.levels=2;if(k==4)shadow.type=1;start();if(k==5)fw_shadow_clear(&dev,0x5d09f8,3,-1);else if(k!=6)clear();if(k==7)fw_shadow_target(&dev,0x5d0fc5,0,&other,-1);else detach();if(k==8)fw_shadow_depth(0x5d0ffc,-1);else if(k!=9)finish();assert(!fw_shadow_slots(&dev,8));}
reset();start();clear();detach();finish();fw_shadow_target(&dev,0x49b497,0,&surface,0);assert(!fw_shadow_slots(&dev,8)&&shadow.refs==1&&surface.refs==1);
reset();start();clear();detach();finish();native_texture=&asset;assert(!fw_shadow_slots(&dev,8));fw_shadow_reset();assert(shadow.refs==1&&surface.refs==1);
puts("actual shadow tracker: complete writer sequence, exact sampler/alias identity, frame isolation, 10 rejected paths and reference cleanup PASS");}
