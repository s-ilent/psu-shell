/* Host fixture for the real executor, with a mock D3D9 method table. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;typedef int32_t GHR;
#define WIN
#define COUNT(a) (sizeof(a)/sizeof(*(a)))
#define GM(o,n,t) ((t)(*(void***)(o))[n])
typedef GHR(*G0)(void*),(*GBSetStream)(void*,u32,void*,u32,u32),(*Gout)(void*,void*),(*Gbind)(void*,u32,void*),(*GBConst)(void*,u32,const float*,u32),(*Gset2)(void*,u32,u32,u32),(*Gdrawidx)(void*,u32,int,u32,u32,u32,u32),(*Gobj)(void*,u32,void**),(*GBGetStream)(void*,u32,void**,u32*,u32*),(*GBStateBlock)(void*,u32,void**),(*Gget)(void*,u32,u32*),(*Gdrawidxup)(void*,u32,u32,u32,u32,const void*,u32,const void*,u32),(*Gdrawup)(void*,u32,u32,const void*,u32),(*Gdraw)(void*,u32,u32,u32),(*Gclear)(void*,u32,const void*,u32,u32,float,u32);
typedef struct{u32 w,h;}GDesc;typedef struct{u32 active,mode;}WBChange;typedef struct{void*vs,*ps;u32 active,slot,pixel_lit;}NSChange;typedef u32(*GU0)(void*);
enum{RP_LIT=0,RP_CHARACTER=4,RP_NATIVE_N=8,NS_SLOTS=19,RP_WORLD_FIXED_COLOUR=1,FEATURE_LIVE_GRAPHICS_TEST=1};
static void *devtable[120],*blocktable[6],**dev=devtable;
static void*vs_table[2],**ao_vs=vs_table;static int base_vs,orig_vs;static int target,depth,vertex,index,shader,ao_tex,normal_tex,base_shader,orig_vb,orig_ib,orig_ps;
typedef struct {void *vs,*ps,*tex[6],*vb,*ib;u32 off,stride,vp[6],rs[210],ss[6][12];float pc[100][4],projection[4];}State;
static State live,original;
typedef struct{void**v;State saved;}Block;
static Block packets[3],boundary[2];
static struct RPDraw{void*state,*vb,*ib,*geometry_ps;u32 offset,stride,type,min,verts,start,count;int base;u32 alpha_gate,material,world,forward,pixel_lit;void*forward_vs;float forward_projection[4];}rp_draw[3];
static u32 rp_count,rp_forward_pending,rp_forward_lost,rp_geom_pending,rp_frame=1,g_frames=1,dn_w=640,dn_h=480,dn_frame=1,ao_pending_frame=1,dn_fault,pl_fault,ms_scene_lost,g_capture_active,g_capture_requested,g_recording,dn_closed,render_scene_open=1;
static void *rp_target=&target,*rp_native_depth=&depth,*ao_pending_texture=&ao_tex,*dn_tex=&normal_tex,*de_shader[6]={0,0,&shader,&shader,0,&shader};
static int active=1,feature=1,stage_ok=1,fail_bind,fail_draw,fail_capture,fail_restore,fail_reserve,allocations,captures,draws,order[6],enhanced[6],messages,flushes;
static void ms_release(void**p){*p=0;}static int ms_desc(void*t,GDesc*d){assert(t==&target);d->w=640;d->h=480;return 1;}
static int gp_active(void*d){return d==&dev&&active;}static int gp_live_active(void){return active;}static int gp_scene_a(void*d){return gp_active(d);}static int feature_enabled(u32 f){return f==FEATURE_LIVE_GRAPHICS_TEST&&feature;}
static int de_compile(void*d){return gp_active(d);}static int rp_flush_geometry(void*d){assert(gp_active(d));rp_geom_pending=0;flushes++;return 1;}
static u32 fw_shadow_ready_count,fw_shadow_reject;static int mask_current=1,shadow_current=1,vs_refs;static u32 pl_combiner,pl_third_op,tex_mask,fw_tex_tagged,fw_tex_revoked,fw_tex_rejected,fw_tex_drains,fw_tex_cross_thread,fw_tex_fault;
#include "forward_texture_policy.inc"
static void*pl_geometry_shader(void*d){return &shader;}
static int md_replay_current(void*d){return mask_current;}
static int mt_tracking(void){return 1;}
static int ns_live_pair(u32 slot,void*v,void*p){return slot==9&&v==&base_vs&&p==&base_shader;}
static struct {const char*name;}ns_programs[]={{"SceneN"}};static u32 ns_vs[19]={0};
static int ns_equal_name(const char*a,const char*b){return !strcmp(a,b);}
static u32 rp_native_kind(u32 slot,int desert){return slot==9?RP_NATIVE_N:99;}
static int rp_native_material(u32 k){return k==RP_NATIVE_N;}
static u32 rp_diffuse_textures(u32 k){return 0;}
static int fw_shadow_slots(void*d,u32 kind){return shadow_current&&kind==RP_NATIVE_N;}
static void*ns_ao_compile(void*d,u32 kind,u32 stage){return stage?&shader:&ao_vs;}
static void*ns_ao_compile_variant(void*d,u32 kind,u32 stage,u32 mode){return ns_ao_compile(d,kind,stage);}
static int de_projection(float*p,float*out){for(int j=0;j<4;j++)out[j]=p[j];return 1;}
static u32 addvs(void*p){assert(p==&ao_vs);return ++vs_refs;}
#include "forward_vertex.inc"
static int fw_texture_slots(void*d,u32 mask){return (mask&tex_mask)==mask;}
static int rp_stage_geometry_ex(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 kind,u32 world,void*ps,int barriers){assert(barriers==(kind!=RP_WORLD_FIXED_COLOUR));(void)min;(void)verts;(void)start;(void)count;assert(gp_active(d)&&(kind<=4||kind==RP_NATIVE_N)&&world&&ps==&shader);if(!stage_ok)return 0;u32 i=rp_count++;assert(i<3);packets[i].saved=live;rp_draw[i]=(struct RPDraw){&packets[i],&vertex,&index,ps,4,16,type,0,3,0,1,base,0,kind,world,0};rp_geom_pending++;return 1;}
static void g_msg(const char*m){assert(m);messages++;}static char*put(char*b,const char*s){strcpy(b,s);return b+strlen(s);}static char*g_num(char*b,const char*s,u32 n){return b+sprintf(b,"%s%u",s,n);}static void g_emit(const char*b,const char*e){assert(b<=e);}
static GHR apply(void*p){live=((Block*)p)->saved;return 0;}static GHR ms_restore_block(void*p){if(fail_restore&(p==&boundary[0]?1:2))return -1;return apply(p);}
static GHR rt(void*d,u32 i,void**p){assert(d==&dev&&!i);*p=rp_target;return 0;}static GHR ds(void*d,void*p){assert(d==&dev);*(void**)p=rp_native_depth;return 0;}
static GHR getvp(void*d,void*p){assert(d==&dev);memcpy(p,live.vp,sizeof(live.vp));return 0;}static GHR setvp(void*d,void*p){assert(d==&dev);memcpy(live.vp,p,sizeof(live.vp));return 0;}
static GHR getvb(void*d,u32 i,void**p,u32*o,u32*s){assert(d==&dev&&!i);*p=live.vb;*o=live.off;*s=live.stride;return 0;}static GHR setvb(void*d,u32 i,void*p,u32 o,u32 s){assert(d==&dev&&!i);live.vb=p;live.off=o;live.stride=s;return 0;}
static GHR getib(void*d,void*p){assert(d==&dev);*(void**)p=live.ib;return 0;}static GHR setib(void*d,void*p){assert(d==&dev);live.ib=p;return 0;}
static GHR capture(void*d,u32 i,void**p){assert(d==&dev&&i==1);int k=allocations++;assert(k<3);if(fail_reserve==k+1)return -1;k=k==2?0:k;boundary[k].saved=live;*p=&boundary[k];return 0;}
static GHR recapture(void*p){assert(p==&boundary[0]||p==&boundary[1]);captures++;if(fail_capture&(p==&boundary[0]?1:2))return -1;((Block*)p)->saved=live;return 0;}
static GHR setps(void*d,void*p){assert(d==&dev);live.ps=p;return 0;}static GHR settex(void*d,u32 i,void*p){assert(d==&dev&&i<6);live.tex[i]=p;if(fail_bind&&i==5){fail_bind=0;return -1;}return 0;}
static GHR setconst(void*d,u32 r,const float*p,u32 n){assert(d==&dev&&r+n<=100);memcpy(live.pc[r],p,n*16);return 0;}static GHR setsamp(void*d,u32 j,u32 k,u32 v){assert(d==&dev&&j<6&&k<12);live.ss[j][k]=v;return 0;}
static GHR getproj(void*d,u32 i,u32*v){assert(i==3);for(int j=0;j<16;j++)v[j]=0;for(int j=0;j<4;j++)((float*)v)[j]=(float)(j+1);return 0;}
static GHR setvs(void*d,void*v){live.vs=v;return 0;}static GHR setproj(void*d,u32 i,const float*v,u32 n){assert(i==190&&n==1);memcpy(live.projection,v,16);return 0;}
static GHR getrs(void*d,u32 i,u32*v){assert(d==&dev&&i<210);*v=live.rs[i];return 0;}
static GHR draw(void*d,u32 t,int b,u32 m,u32 v,u32 s,u32 c){assert(d==&dev&&t==4&&m==0&&v==3&&s==0&&c==1&&live.vb==&vertex&&live.ib==&index);assert(live.rs[7]==1&&live.rs[14]==1&&live.rs[23]==4&&live.rs[168]==7&&live.rs[15]==1&&live.rs[27]==0);assert(live.pc[75][0]==(float)b&&live.vp[0]==0&&live.vp[2]==640&&live.vp[3]==480);if(rp_draw[b].material==RP_NATIVE_N){assert(live.vs==(live.ps==&shader?(void*)&ao_vs:(void*)&base_vs));if(live.ps==&shader)assert(live.projection[0]==1&&live.projection[3]==4);}if(live.ps==&shader){assert(live.tex[4]==&ao_tex&&live.tex[5]==&normal_tex&&live.pc[61][2]==1&&live.pc[61][3]==1);if(fail_draw){fail_draw=0;return -1;}}else assert(live.ps==&base_shader);order[draws]=b;enhanced[draws++]=live.ps==&shader;return 0;}
#include "graphics_forward_executor.inc"
static void reset(void){fw_restore_drop();allocations=captures=fail_reserve=0;memset(&live,0,sizeof live);memset(rp_draw,0,sizeof rp_draw);rp_count=rp_forward_pending=rp_forward_lost=rp_geom_pending=fw_fault=fw_queued=fw_draws=fw_baseline=fw_runs=fw_barriers=dn_fault=pl_fault=0;draws=messages=flushes=fail_bind=fail_draw=fail_capture=fail_restore=0;stage_ok=active=feature=mask_current=shadow_current=fw_enabled=1;vs_refs=0;fw_tex_fault=0;tex_mask=pl_combiner=pl_third_op=0;ao_pending_frame=dn_frame=rp_frame=g_frames;live.vp[2]=640;live.vp[3]=480;live.vp[5]=0x3f800000;live.vb=&vertex;live.ib=&index;live.ps=&base_shader;live.vs=&base_vs;live.rs[7]=live.rs[14]=live.rs[15]=1;live.rs[23]=4;live.rs[168]=7;}
static void stage(void){WBChange c={1,0};for(int i=0;i<3;i++){live.pc[75][0]=(float)i;assert(fw_try_stage(&dev,4,i,0,3,0,1,0x7248b3,&c));}assert(rp_forward_pending==3&&draws==0);live.ps=&orig_ps;live.vb=&orig_vb;live.ib=&orig_ib;live.off=32;live.stride=64;live.pc[75][0]=-1;live.rs[14]=0;original=live;}
int main(void){assert(!fw_enabled);vs_table[1]=addvs;devtable[45]=getproj;devtable[92]=setvs;devtable[94]=setproj;blocktable[5]=apply;for(int i=0;i<3;i++)packets[i].v=blocktable;boundary[0].v=boundary[1].v=blocktable;blocktable[4]=recapture;devtable[38]=rt;devtable[40]=ds;devtable[48]=getvp;devtable[47]=setvp;devtable[101]=getvb;devtable[100]=setvb;devtable[105]=getib;devtable[104]=setib;devtable[59]=capture;devtable[107]=setps;devtable[65]=settex;devtable[109]=setconst;devtable[69]=setsamp;devtable[58]=getrs;devtable[82]=draw;
reset();WBChange safe={1,0};fw_enabled=0;assert(fw_can_withhold_colour());assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&safe));assert(!rp_count&&!rp_forward_pending&&!rp_forward_lost);
for(int k=0;k<6;k++){reset();stage();if(k==1)fail_bind=1;if(k==2)fail_bind=1;if(k==3)ao_pending_frame=0;if(k==4){live.vp[0]=2;original=live;}if(k==5)fw_barrier(&dev);else assert(fw_drain(&dev,1));assert(draws==3&&!rp_forward_pending&&!rp_forward_lost&&!fw_fault&&!memcmp(&live,&original,sizeof live));for(int i=0;i<3;i++){assert(order[i]==i&&enhanced[i]==(k==0)&&rp_draw[i].forward==(k==0?2:3));}assert(fw_draws==(k==0?3:0)&&fw_baseline==(k==0?0:3));}
reset();stage();fail_capture=1;assert(fw_drain(&dev,1)&&draws==3&&captures==2&&allocations==2&&!rp_forward_lost&&!memcmp(&live,&original,sizeof live));
reset();stage();fail_capture=3;assert(fw_drain(&dev,1)&&draws==3&&allocations==3&&!rp_forward_lost&&!memcmp(&live,&original,sizeof live));
reset();stage();fail_capture=3;fail_reserve=3;assert(!fw_drain(&dev,1)&&fw_fault&&!fw_enabled&&rp_forward_lost==3&&!draws&&!rp_forward_pending&&!memcmp(&live,&original,sizeof live));
reset();stage();fail_draw=1;assert(!fw_drain(&dev,1)&&fw_fault&&!fw_enabled&&rp_forward_lost==1&&draws==2&&order[0]==1&&order[1]==2&&!rp_forward_pending&&!memcmp(&live,&original,sizeof live));
for(int i=1;i<=2;i++){reset();fail_reserve=i;WBChange w={1,0};assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&w)&&!rp_forward_pending&&!rp_count&&!fw_restore_blocks[0]&&!fw_restore_blocks[1]);}
reset();stage();fail_restore=1;assert(fw_drain(&dev,1)&&draws==3&&!fw_fault&&!memcmp(&live,&original,sizeof live));
reset();stage();fail_restore=3;assert(!fw_drain(&dev,1)&&fw_fault&&!fw_enabled&&dn_fault&&pl_fault&&draws==3&&!rp_forward_pending&&!rp_forward_lost);
reset();WBChange c={1,0};fw_enabled=0;assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&c)&&!rp_count&&!draws);fw_enabled=1;fw_tex_fault=1;assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&c)&&!rp_count&&!draws);fw_tex_fault=0;feature=0;assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&c));feature=1;c.mode=1;assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&c));c.mode=0;live.rs[27]=1;assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&c));live.rs[27]=0;stage_ok=0;assert(!fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&c));assert(!rp_count&&!rp_forward_pending&&!draws);
reset();tex_mask=1;WBChange wt={1,1};assert(fw_try_stage(&dev,4,0,0,3,0,1,0x7248b3,&wt));assert(rp_draw[0].material==2);wt.mode=2;assert(!fw_try_stage(&dev,4,1,0,3,0,1,0x7248b3,&wt));tex_mask=3;live.pc[75][0]=1;assert(fw_try_stage(&dev,4,1,0,3,0,1,0x7248b3,&wt));assert(rp_draw[1].material==3);pl_combiner=1;pl_third_op=4;assert(!fw_try_stage_lit(&dev,4,2,0,3,0,1,0x724947,5,0));tex_mask=7;live.pc[75][0]=2;assert(fw_try_stage_lit(&dev,4,2,0,3,0,1,0x724947,5,0));assert(rp_draw[2].material==RP_LIT);original=live;assert(fw_drain(&dev,1)&&draws==3&&fw_draws==3&&!memcmp(&live,&original,sizeof live));
for(int k=0;k<3;k++){reset();tex_mask=1;mask_current=0;assert(!fw_try_stage_lit(&dev,4,0,0,3,0,1,0x724947,5,1));mask_current=1;assert(fw_try_stage_lit(&dev,4,0,0,3,0,1,0x724947,5,1));assert(rp_draw[0].material==RP_CHARACTER);NSChange nc={&base_vs,&base_shader,1,9};live.pc[75][0]=1;shadow_current=0;assert(!fw_try_stage_native(&dev,4,1,0,3,0,1,0x724947,5,&nc));shadow_current=1;assert(fw_try_stage_native(&dev,4,1,0,3,0,1,0x724947,5,&nc));assert(rp_draw[1].forward_vs==&ao_vs&&vs_refs==1);live.vs=&orig_vs;original=live;if(k==1)fail_bind=1;assert(fw_drain(&dev,k!=2)&&draws==2&&enhanced[0]==(k==0)&&enhanced[1]==(k==0)&&!memcmp(&live,&original,sizeof live));}
puts("actual forward executor: 6 ordered drain scenarios, 2 failure scenarios, 6 admission rejections and restoration checks PASS");}
