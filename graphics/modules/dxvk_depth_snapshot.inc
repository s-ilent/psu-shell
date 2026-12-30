/* Private depth acquisition fallback. Upstream ID3D9VkInteropDevice and
 * ID3D9VkInteropTexture only. No new Vulkan device/queue, no vendor override.
 * Submit on DXVK's graphics queue after flush and lock; restore original
 * layouts in the same command buffer. Keep interop refs until fence signals.
 * At most three in flight. Ordinary rendering never waits for GPU completion. */
#include "dxvk_depth_abi.h"
typedef void (WIN* DVGetHandles)(void*,DVDispatch*,DVDispatch*,DVDispatch*);
typedef void (WIN* DVGetQueue)(void*,DVDispatch*,u32*,u32*);
typedef void (WIN* DVInteropCall)(void*);
typedef GHR (WIN* DVGetImage)(void*,DVHandle*,u32*,DVImageInfo*);
typedef struct { DVHandle handle; u32 layout; DVImageInfo info; } DVImage;
typedef struct { void *src,*dst; DVHandle pool,fence,srcView,dstView; DVDispatch cmd; int pending; } DVSlot;
static struct {
    void* owner; void* interop; DVDispatch device,queue; u32 family; int teardownFault;
    DVCreatePool createPool; DVDestroy destroyPool; DVAlloc alloc; DVBegin begin; DVEnd end;
    DVCreateFence createFence; DVDestroy destroyFence; DVStatus status; DVWait wait;
    DVResetPool resetPool; DVResetFences resetFences; DVEnd queueIdle;
    DVCreateView createView; DVDestroy destroyView; DVBarriers barrier; DVCopyImage copy;
    DVBeginRendering beginRendering; DVEndRendering endRendering; DVQueueSubmit submit;
    DVSlot slot[3];
} dv;
static const u32 dv_texture_iid[4]={0xd56344f5u,0x46fd8d35u,0xc3946d80u,0xc172b451u};
static const u32 dv_device_iid[4]={0x2eaa4b89u,0x4bdb0107u,0x540ff787u,0xe03c491cu};
static void dv_release_images(DVSlot* s)
{
    if(s->srcView) dv.destroyView(dv.device,s->srcView,0);
    if(s->dstView) dv.destroyView(dv.device,s->dstView,0);
    s->srcView=s->dstView=0;
    ms_release(&s->src); ms_release(&s->dst);
    s->pending=0;
}
static void dv_drop(DVSlot* s)
{
    dv_release_images(s);
    if(s->fence) dv.destroyFence(dv.device,s->fence,0);
    if(s->pool) dv.destroyPool(dv.device,s->pool,0);
    *s=(DVSlot){0};
}
static void dv_retire(DVSlot* s)
{
    dv_release_images(s);
    if(dv.resetPool(dv.device,s->pool,0)!=0 || dv.resetFences(dv.device,1,&s->fence)!=0)
        dv_drop(s);
}
static void dv_free(void)
{
    for(u32 i=0;i<COUNT(dv.slot);i++) {
        DVSlot* s=&dv.slot[i];
        /* Only lifecycle teardown waits. On device loss Vulkan returns error;
           all owned handles still need destruction. */
        if(s->pending) {
            int hr=dv.wait(dv.device,1,&s->fence,1,~(DVHandle)0);
            if(hr!=0 && hr!=-4) {
                /* Unexpected wait failure: do not free a potentially live
                   command buffer. Last-resort queue drain, lifecycle only. */
                GM(dv.interop,6,DVInteropCall)(dv.interop);
                GM(dv.interop,7,DVInteropCall)(dv.interop);
                hr=dv.queueIdle(dv.queue);
                GM(dv.interop,8,DVInteropCall)(dv.interop);
                if(hr!=0 && hr!=-4) { dv.teardownFault=1; return; }
            }
        }
        dv_drop(s);
    }
    ms_release(&dv.interop); dv.owner=0; dv.device=dv.queue=0; dv.teardownFault=0;
}
static int dv_prepare(void* d)
{
    DVDispatch instance=0,physical=0; DVProc gip,gdp; HANDLE loader;
    if(dv.teardownFault) return 0;
    if(dv.owner==d && dv.interop) return 1;
    if(dv.interop) return 0; /* lifecycle owner must retire the old device */
    loader=GetModuleHandleA("vulkan-1.dll");
    if(!loader) return 0;
    if(GM(d,0,DFQueryInterface)(d,dv_device_iid,&dv.interop)<0 || !dv.interop) goto fail;
    GM(dv.interop,3,DVGetHandles)(dv.interop,&instance,&physical,&dv.device);
    GM(dv.interop,4,DVGetQueue)(dv.interop,&dv.queue,0,&dv.family);
    if(!instance || !physical || !dv.device || !dv.queue) goto fail;
    gip=(DVProc)GetProcAddress(loader,"vkGetInstanceProcAddr");
    if(!gip || !(gdp=(DVProc)gip(instance,"vkGetDeviceProcAddr"))) goto fail;
#define DV_LOAD(field,type,name) do { dv.field=(type)gdp(dv.device,name); if(!dv.field) goto fail; } while(0)
    DV_LOAD(createPool,DVCreatePool,"vkCreateCommandPool"); DV_LOAD(destroyPool,DVDestroy,"vkDestroyCommandPool");
    DV_LOAD(alloc,DVAlloc,"vkAllocateCommandBuffers"); DV_LOAD(begin,DVBegin,"vkBeginCommandBuffer"); DV_LOAD(end,DVEnd,"vkEndCommandBuffer");
    DV_LOAD(createFence,DVCreateFence,"vkCreateFence"); DV_LOAD(destroyFence,DVDestroy,"vkDestroyFence");
    DV_LOAD(status,DVStatus,"vkGetFenceStatus"); DV_LOAD(wait,DVWait,"vkWaitForFences");
    DV_LOAD(resetPool,DVResetPool,"vkResetCommandPool"); DV_LOAD(resetFences,DVResetFences,"vkResetFences");
    DV_LOAD(queueIdle,DVEnd,"vkQueueWaitIdle");
    DV_LOAD(createView,DVCreateView,"vkCreateImageView"); DV_LOAD(destroyView,DVDestroy,"vkDestroyImageView");
    DV_LOAD(barrier,DVBarriers,"vkCmdPipelineBarrier"); DV_LOAD(copy,DVCopyImage,"vkCmdCopyImage");
    DV_LOAD(submit,DVQueueSubmit,"vkQueueSubmit");
#undef DV_LOAD
    /* Vulkan 1.3 dynamic rendering (required by the inspected upstream DXVK).
       Older devices without these entry points can still use plain copies. */
    dv.beginRendering=(DVBeginRendering)gdp(dv.device,"vkCmdBeginRendering");
    dv.endRendering=(DVEndRendering)gdp(dv.device,"vkCmdEndRendering");
    dv.owner=d; return 1;
fail:
    ms_release(&dv.interop); dv.device=dv.queue=0; return 0;
}
static int dv_layout(u32 l)
{
    return l==DV_GENERAL || l==DV_DS_ATTACHMENT || l==DV_DS_READONLY ||
           l==DV_DEPTH_READ_STENCIL_ATTACHMENT || l==DV_DEPTH_ATTACHMENT_STENCIL_READ;
}
static int dv_image(void* object,void** interop,DVImage* x)
{
    x->info.sType=14;
    return GM(object,0,DFQueryInterface)(object,dv_texture_iid,interop)>=0 && *interop &&
        GM(*interop,3,DVGetImage)(*interop,&x->handle,&x->layout,&x->info)>=0 && x->handle && dv_layout(x->layout) &&
        x->info.type==1 && x->info.tiling==0 && x->info.sharing==0 && x->info.mips==1 && x->info.layers==1 &&
        x->info.extent.depth==1 && (x->info.format==DV_D24S8 || x->info.format==DV_D32S8);
}
static int dv_validate(const DVImage* a,const DVImage* b,u32 w,u32 h,u32 samples)
{
    return w && h && a->handle!=b->handle && a->info.format==b->info.format &&
        a->info.extent.width==w && a->info.extent.height==h && b->info.extent.width==w && b->info.extent.height==h &&
        a->info.samples==(samples?samples:1) && b->info.samples==1 &&
        (samples==0 || samples==2 || samples==4 || samples==8) && (b->info.usage&DV_SAMPLED) &&
        (samples ? ((a->info.usage&DV_ATTACHMENT) && (b->info.usage&DV_ATTACHMENT)) :
                   ((a->info.usage&DV_TRANSFER_SRC) && (b->info.usage&DV_TRANSFER_DST)));
}
static void dv_barriers(DVDispatch cmd,const DVImage* a,const DVImage* b,u32 la,u32 lb,int restore)
{
    DVBarrier x[2]={{45,0,DV_MEMORY_RW,DV_MEMORY_RW,a->layout,la,~0u,~0u,a->handle,{DV_DS,0,1,0,1}},
                    {45,0,DV_MEMORY_RW,DV_MEMORY_RW,b->layout,lb,~0u,~0u,b->handle,{DV_DS,0,1,0,1}}};
    if(restore) { x[0].oldLayout=la; x[0].newLayout=a->layout; x[1].oldLayout=lb; x[1].newLayout=b->layout; }
    dv.barrier(cmd,DV_ALL_COMMANDS,DV_ALL_COMMANDS,0,0,0,0,0,2,x);
}
static int dv_view(const DVImage* x,DVHandle* view)
{
    DVViewInfo v={15,0,0,x->handle,1,x->info.format,{0,0,0,0},{DV_DS,0,1,0,1}};
    return dv.createView(dv.device,&v,0,view)==0 && *view;
}
/* 1=submitted, 0=unsupported/error, -1=all slots busy (native this frame). */
static int dv_snapshot(void* d,void* src,void* dst,u32 w,u32 h,u32 samples)
{
    DVSlot* s=0; DVImage a={0},b={0}; int result=0; u32 la,lb;
    if(!dv_prepare(d)) return 0;
    for(u32 i=0;i<COUNT(dv.slot);i++) {
        DVSlot* p=&dv.slot[i];
        if(p->pending) { int status=dv.status(dv.device,p->fence); if(status==0) dv_retire(p); else if(status!=1) return 0; }
        if(!p->pending && !s) s=p;
    }
    if(!s) return -1;
    if(!dv_image(src,&s->src,&a) || !dv_image(dst,&s->dst,&b) || !dv_validate(&a,&b,w,h,samples)) goto done;
    if(samples && (!dv.beginRendering || !dv.endRendering || !dv_view(&a,&s->srcView) || !dv_view(&b,&s->dstView))) goto done;
    if(!s->pool) {
        DVPoolInfo pool={39,0,1,dv.family}; DVFenceInfo fence={8,0,0};
        if(dv.createPool(dv.device,&pool,0,&s->pool)!=0 || !s->pool ||
           dv.createFence(dv.device,&fence,0,&s->fence)!=0 || !s->fence) goto done;
        DVAllocInfo alloc={40,0,s->pool,0,1};
        if(dv.alloc(dv.device,&alloc,&s->cmd)!=0 || !s->cmd) goto done;
    }
    DVBeginInfo begin={42,0,1,0};
    if(dv.begin(s->cmd,&begin)!=0) goto done;
    la=samples?DV_DS_ATTACHMENT:DV_SRC; lb=samples?DV_DS_ATTACHMENT:DV_DST;
    dv_barriers(s->cmd,&a,&b,la,lb,0);
    if(samples) {
        /* Resolve sample zero for depth AND stencil, preserving the source
           with LOAD/STORE. No draw, no pipeline, no source clear. */
        DVAttachment attach={1000044001,0,s->srcView,DV_DS_ATTACHMENT,1,s->dstView,DV_DS_ATTACHMENT,0,0,{0}};
        DVRendering render={1000044000,0,0,0,0,w,h,1,0,0,0,&attach,&attach};
        dv.beginRendering(s->cmd,&render); dv.endRendering(s->cmd);
    } else {
        DVCopy region[2]={{{DV_DEPTH,0,0,1},{0,0,0},{DV_DEPTH,0,0,1},{0,0,0},{w,h,1}},
                          {{DV_STENCIL,0,0,1},{0,0,0},{DV_STENCIL,0,0,1},{0,0,0},{w,h,1}}};
        dv.copy(s->cmd,a.handle,la,b.handle,lb,2,region);
    }
    dv_barriers(s->cmd,&a,&b,la,lb,1);
    if(dv.end(s->cmd)!=0) goto done;
    /* GetVulkanImageInfo describes layouts after this flush. DXVK's lock
       drains its pending submissions; no D3D calls until unlock. */
    GM(dv.interop,6,DVInteropCall)(dv.interop);
    GM(dv.interop,7,DVInteropCall)(dv.interop);
    DVSubmit submit={4,0,0,0,0,1,&s->cmd,0,0};
    result=dv.submit(dv.queue,1,&submit,s->fence)==0;
    GM(dv.interop,8,DVInteropCall)(dv.interop);
    if(result) { s->pending=1; return 1; }
done:
    dv_drop(s); return 0;
}
