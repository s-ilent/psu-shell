#ifndef PSU_DXVK_DEPTH_ABI_H
#define PSU_DXVK_DEPTH_ABI_H
/* Minimal Vulkan C ABI for the existing DXVK queue, no Vulkan SDK dependency.
 * Layouts and constants: Khronos Vulkan 1.3 API (vulkan_core.h, Apache-2.0 OR MIT).
 * Non-dispatchable handles are 64-bit, including on the game's x86 build. */
typedef unsigned long long DVHandle;
typedef void* DVDispatch;
typedef struct { u32 width,height,depth; } DVExtent;
typedef struct { int x,y,z; } DVOffset;
typedef struct { u32 sType; const void* next; u32 flags,type,format; DVExtent extent;
    u32 mips,layers,samples,tiling,usage,sharing,queueCount; const u32* queues; u32 initialLayout; } DVImageInfo;
typedef struct { u32 aspects,baseMip,mipCount,baseLayer,layerCount; } DVRange;
typedef struct { u32 aspects,mip,baseLayer,layerCount; } DVLayers;
typedef struct { DVLayers src; DVOffset srcOffset; DVLayers dst; DVOffset dstOffset; DVExtent extent; } DVCopy;
typedef struct { u32 sType; const void* next; u32 srcAccess,dstAccess,oldLayout,newLayout,srcFamily,dstFamily;
    DVHandle image; DVRange range; } DVBarrier;
typedef struct { u32 sType; const void* next; u32 flags,family; } DVPoolInfo;
typedef struct { u32 sType; const void* next; DVHandle pool; u32 level,count; } DVAllocInfo;
typedef struct { u32 sType; const void* next; u32 flags; const void* inheritance; } DVBeginInfo;
typedef struct { u32 sType; const void* next; u32 flags; } DVFenceInfo;
typedef struct { u32 sType; const void* next; u32 waits; const DVHandle* waitSem; const u32* waitStages;
    u32 count; const DVDispatch* commands; u32 signals; const DVHandle* signalSem; } DVSubmit;
typedef struct { u32 sType; const void* next; u32 flags; DVHandle image; u32 viewType,format,components[4]; DVRange range; } DVViewInfo;
typedef struct { u32 sType; const void* next; DVHandle view; u32 layout,resolveMode; DVHandle resolveView;
    u32 resolveLayout,loadOp,storeOp,clear[4]; } DVAttachment;
typedef struct { u32 sType; const void* next; u32 flags; int x,y; u32 width,height,layers,viewMask,colorCount;
    const DVAttachment *colors,*depth,*stencil; } DVRendering;
#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
_Static_assert(sizeof(DVPoolInfo)==16 && sizeof(DVAllocInfo)==24 && sizeof(DVBeginInfo)==16,"Vulkan command ABI");
_Static_assert(sizeof(DVFenceInfo)==12 && sizeof(DVSubmit)==36 && sizeof(DVCopy)==68,"Vulkan submission ABI");
_Static_assert(sizeof(DVImageInfo)==68,"VkImageCreateInfo x86 ABI");
_Static_assert(sizeof(DVBarrier)==64,"VkImageMemoryBarrier x86 ABI");
_Static_assert(sizeof(DVViewInfo)==72,"VkImageViewCreateInfo x86 ABI");
_Static_assert(sizeof(DVAttachment)==64,"VkRenderingAttachmentInfo x86 ABI");
_Static_assert(sizeof(DVRendering)==52,"VkRenderingInfo x86 ABI");
#endif
enum { DV_DEPTH=2,DV_STENCIL=4,DV_DS=6, DV_TRANSFER_SRC=1,DV_TRANSFER_DST=2,DV_SAMPLED=4,DV_ATTACHMENT=32,
    DV_GENERAL=1,DV_DS_ATTACHMENT=3,DV_DS_READONLY=4,DV_SRC=6,DV_DST=7,
    DV_DEPTH_READ_STENCIL_ATTACHMENT=1000117000,DV_DEPTH_ATTACHMENT_STENCIL_READ=1000117001,
    DV_D24S8=129,DV_D32S8=130,DV_ALL_COMMANDS=0x10000,DV_MEMORY_RW=0x18000 };
typedef void (WIN* DVVoid)(void);
typedef DVVoid (WIN* DVProc)(DVDispatch,const char*);
typedef int (WIN* DVCreatePool)(DVDispatch,const DVPoolInfo*,const void*,DVHandle*);
typedef int (WIN* DVAlloc)(DVDispatch,const DVAllocInfo*,DVDispatch*);
typedef int (WIN* DVBegin)(DVDispatch,const DVBeginInfo*);
typedef int (WIN* DVEnd)(DVDispatch);
typedef int (WIN* DVCreateFence)(DVDispatch,const DVFenceInfo*,const void*,DVHandle*);
typedef int (WIN* DVStatus)(DVDispatch,DVHandle);
typedef int (WIN* DVResetPool)(DVDispatch,DVHandle,u32);
typedef int (WIN* DVResetFences)(DVDispatch,u32,const DVHandle*);
typedef int (WIN* DVWait)(DVDispatch,u32,const DVHandle*,u32,DVHandle);
typedef void (WIN* DVDestroy)(DVDispatch,DVHandle,const void*);
typedef int (WIN* DVCreateView)(DVDispatch,const DVViewInfo*,const void*,DVHandle*);
typedef void (WIN* DVBarriers)(DVDispatch,u32,u32,u32,u32,const void*,u32,const void*,u32,const DVBarrier*);
typedef void (WIN* DVCopyImage)(DVDispatch,DVHandle,u32,DVHandle,u32,u32,const DVCopy*);
typedef void (WIN* DVBeginRendering)(DVDispatch,const DVRendering*);
typedef void (WIN* DVEndRendering)(DVDispatch);
typedef int (WIN* DVQueueSubmit)(DVDispatch,u32,const DVSubmit*,DVHandle);
#endif
