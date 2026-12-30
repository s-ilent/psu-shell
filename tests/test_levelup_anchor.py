"""Host test of actual anchor capture and one-shot project association."""
from _repo import ROOT as _REPO_ROOT
from source_view import source
from source_slice import declaration_range
from pathlib import Path
import subprocess,tempfile
s=declaration_range(source(), 'static struct {u32 wrapper,project,w,h;',
                    'static u32 levelup_anchor_target=').replace('__cdecl ','')
for addr,n in [('0xa6c750','width'),('0xa6c754','height')]:s=s.replace('*(volatile u32*)'+addr,n)
head=r'''
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <sys/mman.h>
typedef uint32_t u32;
static u32 width=3840,height=2160;
typedef struct {u32 levelup_valid,levelup_w,levelup_h;float levelup_x,levelup_y;} Project;
static Project p[2];static Project *find_project(u32 x){return x==1?&p[0]:x==2?&p[1]:0;}
static int eligible(u32 w,u32 h){return psu_ui_scaled_display(w,h);}
static u32 floatbits(float f){union{u32 u;float f;}v;v.f=f;return v.u;}
static char *put_char(char *p,const char *limit,char c){return p;}
static char *put(char *p,const char *limit,const char*s){return p;}
static char *hex(char *p,const char *limit,u32 v){return p;}
static void emit(const char* area, char *p, char *q, u32 capacity){}
'''
main=r'''
int main(void){
 u32 *obj=mmap(0,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);HOST_CHECK(obj!=MAP_FAILED);
 u32 *ref=obj+64,wrapper=(u32)(uintptr_t)(obj+0x88/4),cast=0x100;
 obj[0]=0x8baae4;obj[0x88/4]=0x8baadc;obj[0x90/4]=1;obj[0xb0/4]=(u32)(uintptr_t)ref;ref[1]=cast;
 capture_levelup_anchor(wrapper,cast,1000,800);record_levelup(1,wrapper,0x595947,0,width,height);
 HOST_CHECK(p[0].levelup_valid&&p[0].levelup_x==1000&&p[0].levelup_y==800);
 p[0].levelup_valid=0;record_levelup(1,wrapper,0x595947,0,width,height);HOST_CHECK(!p[0].levelup_valid);
 for(int i=0;i<100;i++){obj[0x90/4]=1;capture_levelup_anchor(wrapper,cast,1000+i,800);record_levelup(1,wrapper,0x595947,0,width,height);obj[0x90/4]=2;capture_levelup_anchor(wrapper,cast,1500+i,900);record_levelup(2,wrapper,0x595947,0,width,height);HOST_CHECK(p[0].levelup_x==1000+i&&p[1].levelup_x==1500+i);}
 obj[0x90/4]=1;
 for(int i=0;i<8;i++){p[0].levelup_valid=0;
   if(i==0)obj[0]=0;else if(i==1)obj[0x88/4]=0;else if(i==2)obj[0x8c/4]=8;else if(i==3)ref[1]=0;else if(i==4)width=1280;
   capture_levelup_anchor(wrapper,cast,i==5?NAN:1000,800);
   record_levelup(1,wrapper,0x595947,i==6?8:0,width,i==7?1080:height);HOST_CHECK(!p[0].levelup_valid);
   obj[0]=0x8baae4;obj[0x88/4]=0x8baadc;obj[0x8c/4]=0;ref[1]=cast;width=3840;
 }
 capture_levelup_anchor(wrapper,cast,1000,800);record_levelup(2,wrapper,0x595947,0,width,height);p[0].levelup_valid=0;record_levelup(1,wrapper,0x595947,0,width,height);HOST_CHECK(!p[0].levelup_valid);
 munmap(obj,4096);puts("111 anchor capture, project isolation, one-shot consumption and guard checks PASS");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(head+s+main);subprocess.run(['cc','-include',str(_REPO_ROOT/'core/display_domain.h'),'-std=c99','-O2',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
