/* Host tests of the actual interop implementation. No Vulkan runtime needed.
 * Models API order, barriers, resolve parameters, ownership and error handling;
 * not a GPU correctness test. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define WIN
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
typedef unsigned u32; typedef int GHR; typedef void* HANDLE;
#define GM(o,n,T) ((T)(*(void***)(o))[n])
typedef GHR (*DFQueryInterface)(void*,const void*,void**);
#include "graphics/modules/dxvk_depth_abi.h"
typedef struct { void** vt; u32 refs; DVImageInfo info; DVHandle image; u32 layout; } Obj;
static void *devvt[10],*intvt[10],*texvt[4];
static Obj device={.vt=devvt,.refs=1}, interop={.vt=intvt,.refs=1}, source={.vt=texvt,.refs=1}, dest={.vt=texvt,.refs=1};
static int locked,flushed,submitted,completed,copy_calls,resolve_calls,barrier_calls,views,pools,fences,waits;
static int fail_submit,fail_view,fail_end,loader_missing,no_rendering,unsupported_qi,reset_pools,reset_fences,fail_wait,fail_idle;
static u32 current_samples,expected_layout_a=DV_DS_ATTACHMENT,expected_layout_b=DV_DEPTH_READ_STENCIL_ATTACHMENT;
static DVHandle serial=100,live_fences[128]; static int n_fences;
static unsigned char vkdev,vkqueue,vkinstance,vkphysical,vkcmd;
static void ms_release(void** p){if(*p){assert(!locked);Obj* o=*p;assert(o->refs>1);o->refs--;*p=0;}}
static GHR qi(void* obj,const void* id,void** out){assert(!locked);const u32* x=id;*out=0;
    if(unsupported_qi)return -1;
    if(obj==&device){assert(x[0]==0x2eaa4b89u&&x[1]==0x4bdb0107u&&x[2]==0x540ff787u&&x[3]==0xe03c491cu);*out=&interop;}
    else {assert(x[0]==0xd56344f5u&&x[1]==0x46fd8d35u&&x[2]==0xc3946d80u&&x[3]==0xc172b451u);assert(obj==&source||obj==&dest);*out=obj;}
    ((Obj*)*out)->refs++;return 0;}
static void handles(void* o,DVDispatch* i,DVDispatch* p,DVDispatch* d){assert(o==&interop&&!locked);*i=&vkinstance;*p=&vkphysical;*d=&vkdev;}
static void queue(void* o,DVDispatch* q,u32* idx,u32* family){assert(o==&interop&&!locked&&!idx);*q=&vkqueue;*family=7;}
static void flush(void* o){assert(o==&interop&&!locked&&!flushed);flushed=1;}
static void lock(void* o){assert(o==&interop&&!locked&&flushed);locked=1;}
static void unlock(void* o){assert(o==&interop&&locked);locked=flushed=0;}
static GHR image(void* o,DVHandle* h,u32* l,DVImageInfo* info){assert(!locked&&info->sType==14&&!info->next);Obj* a=o;*h=a->image;*l=a->layout;*info=a->info;return 0;}
static int create_pool(DVDispatch d,const DVPoolInfo* p,const void* a,DVHandle* h){assert(d==&vkdev&&p->sType==39&&p->family==7&&!a);*h=++serial;pools++;return 0;}
static void destroy_pool(DVDispatch d,DVHandle h,const void* a){assert(d==&vkdev&&h&&!a&&pools>0&&!locked);pools--;}
static int create_fence(DVDispatch d,const DVFenceInfo* p,const void* a,DVHandle* h){assert(d==&vkdev&&p->sType==8&&!p->flags&&!a);*h=++serial;live_fences[n_fences++]=*h;fences++;return 0;}
static void destroy_fence(DVDispatch d,DVHandle h,const void* a){assert(d==&vkdev&&h&&!a&&fences>0&&!locked);fences--;}
static int status(DVDispatch d,DVHandle h){assert(d==&vkdev&&h&&!locked);return completed?0:1;}
static int wait(DVDispatch d,u32 n,const DVHandle* h,u32 all,DVHandle t){assert(d==&vkdev&&n==1&&*h&&all&&t==~(DVHandle)0&&!locked);waits++;return fail_wait?-1:0;}
static int reset_pool(DVDispatch d,DVHandle h,u32 flags){assert(d==&vkdev&&h&&!flags&&!locked&&completed);reset_pools++;return 0;}
static int reset_fences_fn(DVDispatch d,u32 n,const DVHandle* f){assert(d==&vkdev&&n==1&&*f&&!locked&&completed);reset_fences++;return 0;}
static int queue_idle(DVDispatch q){assert(q==&vkqueue&&locked);return fail_idle?-1:0;}
static int alloc(DVDispatch d,const DVAllocInfo* a,DVDispatch* c){assert(d==&vkdev&&a->sType==40&&a->pool&&a->count==1&&!a->level);*c=&vkcmd;return 0;}
static int begin(DVDispatch c,const DVBeginInfo* b){assert(c==&vkcmd&&b->sType==42&&b->flags==1);return 0;}
static int end(DVDispatch c){assert(c==&vkcmd);return fail_end?-1:0;}
static int create_view(DVDispatch d,const DVViewInfo* v,const void* a,DVHandle* h){assert(d==&vkdev&&v->sType==15&&v->range.aspects==DV_DS&&v->format==source.info.format&&!a);if(fail_view)return -1;*h=++serial;views++;return 0;}
static void destroy_view(DVDispatch d,DVHandle h,const void* a){assert(d==&vkdev&&h&&!a&&views>0&&!locked);views--;}
static void barrier(DVDispatch c,u32 src,u32 dst,u32 flags,u32 n0,const void* b0,u32 n1,const void* b1,u32 n,const DVBarrier* b){
    assert(c==&vkcmd&&src==DV_ALL_COMMANDS&&dst==DV_ALL_COMMANDS&&!flags&&!n0&&!b0&&!n1&&!b1&&n==2);
    u32 la=current_samples?DV_DS_ATTACHMENT:DV_SRC,lb=current_samples?DV_DS_ATTACHMENT:DV_DST;
    for(u32 i=0;i<2;i++){assert(b[i].sType==45&&b[i].srcFamily==~0u&&b[i].dstFamily==~0u&&b[i].range.aspects==DV_DS&&b[i].range.mipCount==1&&b[i].range.layerCount==1&&b[i].srcAccess==DV_MEMORY_RW&&b[i].dstAccess==DV_MEMORY_RW);}
    assert(b[0].image==source.image&&b[1].image==dest.image);
    if(!(barrier_calls%2)){assert(b[0].oldLayout==expected_layout_a&&b[0].newLayout==la&&b[1].oldLayout==expected_layout_b&&b[1].newLayout==lb);}
    else {assert(b[0].oldLayout==la&&b[0].newLayout==expected_layout_a&&b[1].oldLayout==lb&&b[1].newLayout==expected_layout_b);}
    barrier_calls++;
}
static void copy_image(DVDispatch c,DVHandle s,u32 sl,DVHandle d,u32 dl,u32 n,const DVCopy* r){assert(c==&vkcmd&&s==source.image&&d==dest.image&&sl==DV_SRC&&dl==DV_DST&&n==2&&barrier_calls%2);assert(r[0].src.aspects==DV_DEPTH&&r[0].dst.aspects==DV_DEPTH&&r[1].src.aspects==DV_STENCIL&&r[1].dst.aspects==DV_STENCIL);for(u32 i=0;i<n;i++){assert(r[i].extent.width==1152&&r[i].extent.height==648&&r[i].extent.depth==1&&r[i].src.layerCount==1&&r[i].dst.layerCount==1);}copy_calls++;}
static void begin_render(DVDispatch c,const DVRendering* r){assert(c==&vkcmd&&r->sType==1000044000&&r->width==1152&&r->height==648&&r->layers==1&&!r->colorCount&&!r->colors&&r->depth==r->stencil&&barrier_calls%2);const DVAttachment* a=r->depth;assert(a->sType==1000044001&&a->view&&a->resolveView&&a->view!=a->resolveView&&a->layout==DV_DS_ATTACHMENT&&a->resolveLayout==DV_DS_ATTACHMENT&&a->resolveMode==1&&!a->loadOp&&!a->storeOp);resolve_calls++;}
static void end_render(DVDispatch c){assert(c==&vkcmd&&barrier_calls%2);}
static int submit(DVDispatch q,u32 n,const DVSubmit* s,DVHandle f){assert(q==&vkqueue&&n==1&&s->sType==4&&s->count==1&&*s->commands==&vkcmd&&f&&locked&&flushed&&!(barrier_calls%2));submitted++;return fail_submit?-1:0;}
static DVVoid getdev(DVDispatch d,const char* n){assert(d==&vkdev);
#define PROC(name,fn) if(!strcmp(n,"vk" name))return (DVVoid)fn
    PROC("CreateCommandPool",create_pool);PROC("DestroyCommandPool",destroy_pool);PROC("AllocateCommandBuffers",alloc);PROC("BeginCommandBuffer",begin);PROC("EndCommandBuffer",end);PROC("CreateFence",create_fence);PROC("DestroyFence",destroy_fence);PROC("GetFenceStatus",status);PROC("WaitForFences",wait);PROC("ResetCommandPool",reset_pool);PROC("ResetFences",reset_fences_fn);PROC("QueueWaitIdle",queue_idle);PROC("CreateImageView",create_view);PROC("DestroyImageView",destroy_view);PROC("CmdPipelineBarrier",barrier);PROC("CmdCopyImage",copy_image);PROC("QueueSubmit",submit);
    if(!no_rendering){PROC("CmdBeginRendering",begin_render);PROC("CmdEndRendering",end_render);}
#undef PROC
    return 0;}
static DVVoid getinst(DVDispatch i,const char* n){assert(i==&vkinstance&&!strcmp(n,"vkGetDeviceProcAddr"));return (DVVoid)getdev;}
static HANDLE GetModuleHandleA(const char* n){assert(!strcmp(n,"vulkan-1.dll"));return loader_missing?0:&vkdev;}
static void* GetProcAddress(HANDLE h,const char* n){assert(h==&vkdev&&!strcmp(n,"vkGetInstanceProcAddr"));return (void*)getinst;}
#include "graphics/modules/dxvk_depth_snapshot.inc"
static void setup(u32 samples){current_samples=samples;source.info=(DVImageInfo){.sType=14,.type=1,.format=DV_D24S8,.extent={1152,648,1},.mips=1,.layers=1,.samples=samples?samples:1,.usage=DV_ATTACHMENT|DV_TRANSFER_SRC};dest.info=source.info;dest.info.samples=1;dest.info.usage=DV_ATTACHMENT|DV_TRANSFER_DST|DV_SAMPLED;source.image=1;dest.image=2;source.layout=expected_layout_a;dest.layout=expected_layout_b;}
static void clean(void){dv_free();assert(!pools&&!fences&&!views&&!locked&&!flushed&&source.refs==1&&dest.refs==1&&interop.refs==1);}
int main(void){devvt[0]=qi;intvt[3]=handles;intvt[4]=queue;intvt[6]=flush;intvt[7]=lock;intvt[8]=unlock;texvt[0]=qi;texvt[3]=image;
    setup(0);loader_missing=1;assert(!dv_prepare(&device));loader_missing=0;unsupported_qi=1;assert(!dv_prepare(&device));unsupported_qi=0;
    assert(dv_snapshot(&device,&source,&dest,1152,648,0)==1);assert(copy_calls==1&&source.refs==2&&dest.refs==2&&!waits&&submitted==1);
    assert(dv_snapshot(&device,&source,&dest,1152,648,0)==1);assert(dv_snapshot(&device,&source,&dest,1152,648,0)==1);assert(dv_snapshot(&device,&source,&dest,1152,648,0)==-1);assert(source.refs==4&&pools==3&&!waits);
    completed=1;assert(dv_snapshot(&device,&source,&dest,1152,648,0)==1);assert(source.refs==2&&pools==3&&!waits&&reset_pools==3&&reset_fences==3);clean();assert(waits==1);
    for(u32 n=2;n<=8;n*=2){setup(n);assert(dv_snapshot(&device,&source,&dest,1152,648,n)==1);assert(views==2);clean();}
    assert(resolve_calls==3&&copy_calls==4);
    setup(4);no_rendering=1;assert(!dv_snapshot(&device,&source,&dest,1152,648,4));clean();no_rendering=0;
    setup(0);dest.info.format=DV_D32S8;assert(!dv_snapshot(&device,&source,&dest,1152,648,0));clean();
    setup(0);dest.info.usage&=~DV_TRANSFER_DST;assert(!dv_snapshot(&device,&source,&dest,1152,648,0));clean();
    setup(4);dest.info.samples=4;assert(!dv_snapshot(&device,&source,&dest,1152,648,4));clean();
    setup(4);fail_view=1;assert(!dv_snapshot(&device,&source,&dest,1152,648,4));clean();fail_view=0;
    setup(0);fail_end=1;assert(!dv_snapshot(&device,&source,&dest,1152,648,0));clean();fail_end=0;
    setup(4);fail_submit=1;assert(!dv_snapshot(&device,&source,&dest,1152,648,4));clean();fail_submit=0;
    setup(0);assert(dv_snapshot(&device,&source,&dest,1152,648,0)==1);fail_wait=fail_idle=1;dv_free();assert(dv.teardownFault&&source.refs==2&&dest.refs==2&&pools==1&&!dv_prepare(&device));fail_wait=fail_idle=0;clean();assert(!dv.teardownFault);
    puts("PASS upstream DXVK interop: copy, sample-zero 2/4/8, layout round trips, flush/lock/submit/unlock, fence slots, busy fallback, capability and error rejection, lifecycle refs");
    return 0;}
