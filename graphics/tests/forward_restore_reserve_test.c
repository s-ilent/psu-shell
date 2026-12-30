#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t u32; typedef int (*GBStateBlock)(void*,u32,void**); typedef int (*G0)(void*);
#define GM(o,n,T) ((T)(*(void***)(o))[n])
static void *dv[60],*bv[5],**dev=dv;
typedef struct{void **v;int refs,snapshot,id;} Block;
static Block b[2];static int fail_alloc,fail_capture,fail_apply,allocations,captures,live;
static void ms_release(void**p){if(*p){Block*x=*p;assert(x->refs==1);--x->refs;*p=0;}}
static int alloc(void*d,u32 t,void**p){assert(d==&dev&&t==1);int i=allocations++;assert(i<3);if(fail_alloc&(1<<i))return -1;i=i==2?0:i;assert(!b[i].refs);b[i]=(Block){bv,1,live,i};*p=&b[i];return 0;}
static int capture(void*p){Block*x=p;assert(x->refs==1);captures++;if(fail_capture&(1<<x->id))return -1;x->snapshot=live;return 0;}
static int ms_restore_block(void*p){Block*x=p;assert(x->refs==1);if(fail_apply&(1<<x->id))return -1;live=x->snapshot;return 0;}
#include "forward_restore_reserve.inc"
int main(void){dv[59]=alloc;bv[4]=capture;unsigned cases=0;for(int a=0;a<8;a++)for(int c=0;c<4;c++)for(int r=0;r<4;r++){fail_alloc=a;fail_capture=c;fail_apply=r;allocations=captures=0;live=7;int ok=fw_restore_reserve(&dev);assert(ok==!(a&3));if(ok){assert(allocations==2);assert(fw_restore_reserve(&dev)&&allocations==2);live=123;int captured=fw_restore_capture(&dev);unsigned mask=(~c)&3;if(!mask&&!(a&4))mask=1;assert(captured==!!mask&&fw_captured_mask==mask);assert(allocations==(c==3?3:2)&&captures==2);live=456;if(captured){int restored=fw_restore_apply();assert(restored==!!(mask&~r));assert(live==(restored?123:456));}}else assert(!fw_restore_blocks[0]&&!fw_restore_blocks[1]);fw_restore_drop();assert(!b[0].refs&&!b[1].refs);cases++;}printf("%u reserve/capture/restore fault combinations PASS\n",cases);}
