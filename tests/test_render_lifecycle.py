"""Exercise actual observer state and COM wrappers with fake native vtables.
No native game instructions or GPU resources are executed on this host."""
import _repo  # Shared tool import paths
from pathlib import Path
import subprocess,tempfile
head=r'''
#include <stdint.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;typedef void* HANDLE;
#define WIN
#define COUNT(a) (sizeof(a)/sizeof(*(a)))
static char *put(char*p,const char*e,const char*s){return p;}
static char *dec(char*p,const char*e,u32 v){return p;}
static char *hex(char*p,const char*e,u32 v){return p;}
static void emit(const char* area, char*a, char*b, u32 n){}
'''
body=r'''
static void *factory_vt[17],*dev_vt[43];static void **factory=factory_vt,**device=dev_vt,**other=dev_vt;
static int result,step,calls;static u32 releases;
static RenderEvent events[16];static u32 n;
static void observer(const RenderEvent*e,void*c){HOST_CHECK(c==(void*)7);HOST_CHECK(n<COUNT(events));events[n++]=*e;HOST_CHECK(!render_subscribe(observer,c));}
static void second(const RenderEvent*e,void*c){HOST_CHECK(c==(void*)8&&n&&events[n-1].event==e->event);}
static int create(void*f,u32 a,u32 t,HANDLE w,u32 b,void*p,void**out){HOST_CHECK(f==&factory&&a==1&&t==2&&w==(void*)3&&b==4&&p==(void*)5);calls++;*out=&device;return result;}
static int begin(void*d){HOST_CHECK(d==&device||d==&other);calls++;step=1;return result;}
static int end(void*d){HOST_CHECK(d==&device&&n&&events[n-1].event==RENDER_BEFORE_END);calls++;step=2;return result;}
static int present(void*d,const void*s,const void*t,HANDLE w,const void*r){HOST_CHECK(d==&device&&s==(void*)1&&t==(void*)2&&w==(void*)3&&r==(void*)4&&events[n-1].event==RENDER_BEFORE_PRESENT);calls++;step=3;return result;}
static int reset(void*d,void*p){HOST_CHECK(d==&device&&p==(void*)5&&events[n-1].event==RENDER_BEFORE_RESET&&!events[n-1].ready);calls++;return result;}
static u32 release(void*d){HOST_CHECK(d==&device&&events[n-1].event==RENDER_BEFORE_RELEASE&&!render_device);calls++;return ++releases;}
int main(void){
 factory_vt[16]=create;dev_vt[41]=begin;dev_vt[42]=end;dev_vt[17]=present;dev_vt[16]=reset;dev_vt[2]=release;
 HOST_CHECK(!render_subscribe(0,0));HOST_CHECK(render_subscribe(observer,(void*)7));HOST_CHECK(!render_subscribe(observer,(void*)7));HOST_CHECK(render_subscribe(second,(void*)8));
 void*out=0;result=-1;HOST_CHECK(hook_render_create(&factory,1,2,(void*)3,4,(void*)5,&out)==-1&&!n&&!render_device);HOST_CHECK(!render_subscribe(second,0));
 for(u32 i=0;i<1000;i++){
   u32 generation=render_generation;n=0;result=0;
   HOST_CHECK(hook_render_create(&factory,1,2,(void*)3,4,(void*)5,&out)==0&&out==&device);
   HOST_CHECK(n==1&&events[0].event==RENDER_CREATED&&events[0].ready&&events[0].parameters==(void*)5&&render_generation==generation+1);
   HOST_CHECK(hook_render_begin(&other)==0&&n==1); /* Probe/unrelated device ignored. */
   result=-5;HOST_CHECK(hook_render_begin(&device)==-5&&n==2&&!events[1].scene_open);
   result=0;HOST_CHECK(hook_render_begin(&device)==0&&n==3&&events[2].scene_open);
   HOST_CHECK(hook_render_end(&device)==0&&n==5&&events[3].scene_open&&!events[4].scene_open&&step==2);
   result=(int)0x88760868u;HOST_CHECK(hook_render_present(&device,(void*)1,(void*)2,(void*)3,(void*)4)==result&&n==7&&!events[6].ready&&events[6].result==result&&step==3);
   result=-2;HOST_CHECK(hook_render_reset(&device,(void*)5)==-2&&n==9&&!events[8].ready&&render_generation==generation+1);
   result=0;HOST_CHECK(hook_render_reset(&device,(void*)5)==0&&n==11&&events[10].ready&&render_generation==generation+2);
   HOST_CHECK(hook_render_release(&device)==i+1&&n==12&&!events[11].ready&&!render_device);
   HOST_CHECK(hook_render_begin(&other)==0&&n==12);
 }
 HOST_CHECK(calls==10001);printf("1000 device lifecycles, 12000 ordered notifications, %d native forwards PASS\n",calls);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);c=p/'test.c';c.write_text(head+Path('core/render_lifecycle.inc').read_text()+Path('modules/render_lifecycle.inc').read_text()+body)
 subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(c),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
