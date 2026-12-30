"""Real shared lifecycle adapters with mocked D3D9 final-device negotiation."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
ROOT=_REPO_ROOT
source=r'''
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;typedef void *HANDLE;
#define WIN
#define COUNT(a) (sizeof(a)/sizeof(*(a)))
#define PSU_PRESENT_PRECISION 1
#define FEATURE_PRESENT_PRECISION 13
static int enabled=1;
static int feature_enabled(u32 id){HOST_CHECK(id==13);return enabled;}
static char logline[200];
static char*put(char*p,const char*e,const char*s){while(p<e&&*s)*p++=*s++;return p;}
static char*dec(char*p,const char*e,u32 n){char b[20];snprintf(b,sizeof b,"%u",n);return put(p,e,b);}
static char*hex(char*p,const char*e,u32 n){char b[20];snprintf(b,sizeof b,"%08x",n);return put(p,e,b);}
static void emit(const char* area, char*a, char*b, u32 n){HOST_CHECK(b-a<n&&b-a<sizeof logline);memcpy(logline,a,b-a);logline[b-a]=0;}
#include "core/render_lifecycle.inc"
#include "modules/render_lifecycle.inc"
typedef struct {void **vt;int refs;PrecisionDesc desc;} Obj;
static void *fv[17],*dv[43],*sv[13];static Obj factory={fv,1},device={dv,0},back={sv,0};
static PrecisionParams params,original;static void *output;
static int fmt22_checks,fmt35_checks;
static int fault,check_count,create_count,trial_count,native_count,back_count,reset_count,events,created,failed_reset,reset_result;
static int check(void){return ++check_count==fault?-1:0;}
static int display(void*f,u32 a,PrecisionMode*m){HOST_CHECK(f==&factory&&a==2);*m=(PrecisionMode){1920,1080,60,22};return check();}
static u32 modes(void*f,u32 a,u32 fmt){HOST_CHECK(f==&factory&&a==2&&fmt==35);return fault==20?0:2;}
static int enumerate(void*f,u32 a,u32 fmt,u32 i,PrecisionMode*m){HOST_CHECK(f==&factory&&a==2&&fmt==35&&i<2);*m=(PrecisionMode){1920,1080,i?60:120,35};return fault==21?-1:0;}
static int conversion(void*f,u32 a,u32 t,u32 fmt,u32 target){HOST_CHECK(f==&factory&&a==2&&t==1&&fmt==35&&target==22);return check();}
static int type(void*f,u32 a,u32 t,u32 display,u32 fmt,u32 w){HOST_CHECK(f==&factory&&a==2&&t==1&&fmt==35&&display==(w?22:35)&&w==original.windowed);return check();}
static void count_format(u32 display){HOST_CHECK(display==22||display==35);if(display==22)fmt22_checks++;else fmt35_checks++;}
static int format(void*f,u32 a,u32 t,u32 display,u32 use,u32 r,u32 fmt){count_format(display);HOST_CHECK(f==&factory&&a==2&&t==1&&(display==35||(original.windowed&&display==22)));HOST_CHECK((use==(1|0x80000)&&r==1&&fmt==35)||(use==1&&r==1&&(fmt==21||fmt==display))||(use==2&&r==1&&fmt==75)||(use==1&&r==3&&fmt==21));return check();}
static int depth(void*f,u32 a,u32 t,u32 display,u32 fmt,u32 z){count_format(display);HOST_CHECK(f==&factory&&a==2&&t==1&&(display==35||(original.windowed&&display==22))&&z==75&&(fmt==35||fmt==21||fmt==display));return check();}
static u32 release(void*p){Obj*o=p;HOST_CHECK(o->refs>0);return --o->refs;}
static int getback(void*d,u32 i,u32 j,u32 k,void**out){HOST_CHECK(d==&device&&!i&&!j&&!k&&device.refs);back_count++;if(fault==31&&back.desc.format==35)return -1;back.refs++;*out=&back;return 0;}
static int getdesc(void*s,PrecisionDesc*d){HOST_CHECK(s==&back&&back.refs);if(fault==32&&back.desc.format==35)return -1;*d=back.desc;return 0;}
static int create(void*f,u32 a,u32 t,HANDLE w,u32 flags,void*p,void**out){
    PrecisionParams *pp=p,expected=original;HOST_CHECK(f==&factory&&a==2&&t==1&&w==(void*)7&&flags==0x40&&out&&!*out&&!device.refs&&!back.refs);
    create_count++;
    if(pp->format==35){trial_count++;expected.format=35;HOST_CHECK(pp!=&params&&out!=&output&&!memcmp(pp,&expected,sizeof expected));pp->count=1;
        if(fault==30){pp->width=7;return -30;}
    }else{native_count++;HOST_CHECK(pp==&params&&out==&output&&!memcmp(pp,&original,sizeof original));if(fault==34)return -34;}
    device.refs=1;back.desc=(PrecisionDesc){pp->format,1,1,0,0,0,pp->width,pp->height};*out=&device;
    if(pp->format==35&&fault==33)back.desc.format=22;
    if(pp->format==35&&fault==35)back.desc.width--;
    if(pp->format==35&&fault==36)return -36;
    return 0;
}
static int reset(void*d,void*p){HOST_CHECK(d==&device&&p==&params&&!render_ready);reset_count++;return reset_result;}
static void observer(const RenderEvent*e,void*c){HOST_CHECK(c==(void*)7);events++;if(e->event==RENDER_CREATED){created++;HOST_CHECK(e->device==output&&e->parameters==&params&&e->ready&&device.refs==1&&!back.refs);}if(e->event==RENDER_RESET&&e->result<0){failed_reset++;HOST_CHECK(!e->ready);}}
static void setup(int w){original=(PrecisionParams){1920,1080,22,0,0,0,1,7,(u32)w,1,75,0,w?0:60,0x80000000};params=original;output=0;check_count=trial_count=native_count=create_count=back_count=fmt22_checks=fmt35_checks=0;fault=0;}
static void close_device(void){HOST_CHECK(!back.refs&&device.refs==1&&hook_render_release(&device)==0&&!render_device&&!device.refs);output=0;}
static void run(int want,int trial,int native){int before=created;HOST_CHECK(hook_render_create(&factory,2,1,(void*)7,0x40,&params,&output)==0&&output==&device);HOST_CHECK(params.format==want&&trial_count==trial&&native_count==native&&created==before+1);HOST_CHECK(!back.refs&&factory.refs==1);if(want==35){PrecisionParams expected=original;expected.count=1;expected.format=35;HOST_CHECK(!memcmp(&params,&expected,sizeof expected));HOST_CHECK(strstr(logline,"created requested=35 actual=35"));}else HOST_CHECK(!memcmp(&params,&original,sizeof original));close_device();}
int main(void){
 fv[6]=modes;fv[7]=enumerate;fv[8]=display;fv[9]=type;fv[10]=format;fv[12]=depth;fv[13]=conversion;fv[16]=create;dv[2]=release;dv[16]=reset;dv[18]=getback;sv[2]=release;sv[12]=getdesc;HOST_CHECK(render_subscribe(observer,(void*)7));
 int cases=0;
 for(int w=0;w<2;w++){
    setup(w);run(35,1,0);cases++;int checks=check_count;HOST_CHECK(checks==(w?17:9)&&fmt22_checks==(w?8:0)&&fmt35_checks==(w?6:8));
    for(int k=1;k<=checks;k++){setup(w);fault=k;run(22,0,1);cases++;}
    for(int k=30;k<=36;k++)if(k!=34){setup(w);fault=k;run(22,1,1);cases++;}
    setup(w);enabled=0;run(22,0,1);HOST_CHECK(!check_count&&!back_count);enabled=1;cases++;
    setup(w);original.flags=params.flags=1;run(22,0,1);HOST_CHECK(!check_count);cases++;
    setup(w);original.samples=params.samples=4;run(22,0,1);HOST_CHECK(!check_count);cases++;
 }
 setup(0);fault=20;run(22,0,1);cases++;setup(0);fault=21;run(22,0,1);cases++;setup(0);original.refresh=params.refresh=144;run(22,0,1);cases++;
 setup(1);original.flags=params.flags=1;fault=34;int old=created;HOST_CHECK(hook_render_create(&factory,2,1,(void*)7,0x40,&params,&output)==-34&&!output&&created==old&&!device.refs);cases++;
 setup(1);HOST_CHECK(hook_render_create(&factory,2,1,(void*)7,0x40,&params,&output)==0&&params.format==35);u32 generation=render_generation;reset_result=-2;int q=back_count;HOST_CHECK(hook_render_reset(&device,&params)==-2&&reset_count==1&&failed_reset==1&&back_count==q&&!render_ready&&render_generation==generation);reset_result=0;HOST_CHECK(hook_render_reset(&device,&params)==0&&reset_count==2&&render_ready&&render_generation==generation+1&&strstr(logline,"reset requested=35 actual=35"));close_device();cases++;
 printf("%d presentation scenarios; unchanged native fallback parameters, one lifecycle publication per success, reset HRESULTs preserved, balanced references PASS\n",cases);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);c=p/'test.c';c.write_text(source);subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-I',str(ROOT),str(c),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
