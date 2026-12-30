"""Exercise actual scene-family transaction with five native D3D9 mock pairs."""
import _repo  # Shared tool import paths
from pathlib import Path
import subprocess,tempfile,re,struct,sys
src=Path('modules/scene_precision.inc').read_text()
head=r'''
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
typedef uint32_t u32;typedef void* HANDLE;
#define WIN
#define HOST_TEST 1
static u32 render_generation=1;static void *render_device;static int render_ready=1,render_scene_open;
#define SCENE_PAIR(i) native[i]
struct pair {void *texture,*surface;};
/* Use actual ScenePair after its declaration. */
typedef u32(*RenderRelease)(void*);
static void **render_vtable(void *o){return *(void***)o;}
static char *put(char*p,const char*e,const char*s){return p;}static char *dec(char*p,const char*e,u32 v){return p;}static char *hex(char*p,const char*e,u32 v){return p;}static void emit(const char* area, char*a, char*b, u32 n){}
'''
src, count = re.subn(r'(typedef\s+struct\s*\{\s*void\s*\*\s*texture\s*,\s*\*\s*surface\s*;\s*\}\s*ScenePair\s*;)', r'\1\nstatic ScenePair native[5];', src)
assert count == 1
body=r'''
typedef struct Obj {void **vt;int refs;SceneDesc desc;struct Obj*level;} Obj;
static void *dv[41],*fv[13],*sv[13],*tv[19];
static Obj dev={dv,1},factory={fv,1},depth={sv,1,{75,1,2,0,0,0,1921,1081}},back={sv,1,{22,1,1,0,0,0,1921,1081}},oldT[5],oldS[5],newT[5],newS[5];
static void*bound=&back;static int fault,slot,creates;
static u32 release(void*p){Obj*o=p;HOST_CHECK(o->refs>0);return --o->refs;}
static int get(void**p,Obj*o){*p=o;o->refs++;return 0;}
static int owner(void*o,void**p){return get(p,&dev);}
static int creation(void*d,SceneCreation*c){*c=(SceneCreation){2,1,(void*)3,4};return fault==1?-1:0;}
static int mode(void*d,u32 i,SceneMode*m){*m=(SceneMode){1921,1081,60,22};return fault==2?-1:0;}
static int get_factory(void*d,void**p){return get(p,&factory);}
static int get_depth(void*d,void**p){return get(p,&depth);}
static int desc(void*s,SceneDesc*x){*x=((Obj*)s)->desc;return 0;}
static int level_desc(void*s,u32 l,SceneDesc*x){HOST_CHECK(l==0);return desc(s,x);}
static int level_surface(void*s,u32 l,void**p){Obj*o=s;HOST_CHECK(l==0);if(o>=newT&&o<newT+5&&fault==20+(int)(o-newT))return -1;return get(p,o->level);}
static int format(void*f,u32 a,u32 t,u32 m,u32 usage,u32 r,u32 fmt){HOST_CHECK(f==&factory&&a==2&&t==1&&m==22&&r==3&&fmt==36);return fault==3?-1:0;}
static int depth_match(void*f,u32 a,u32 t,u32 m,u32 fmt,u32 z){HOST_CHECK(fmt==36&&z==75);return fault==4?-1:0;}
static int create(void*d,u32 w,u32 h,u32 l,u32 usage,u32 f,u32 pool,void**out,HANDLE*shared){int i=slot++;HOST_CHECK(i<5&&d==&dev&&l==1&&usage==1&&f==36&&!pool&&!shared&&!*out);HOST_CHECK(w==(i==4?960:1921)&&h==(i==4?540:1081));creates++;if(fault==10+i)return -1;newT[i]=(Obj){tv,1,{f,1,1,0,0,0,w,h},&newS[i]};newS[i]=(Obj){sv,0,{f,1,1,0,0,0,w,h}};if(fault==30+i)newS[i].desc.width--;*out=&newT[i];return fault==40+i?-1:0;}
static int get_target(void*d,u32 i,void**p){return get(p,bound);}
static int get_back(void*d,u32 i,u32 j,u32 t,void**p){return get(p,&back);}
static int set_target(void*d,u32 i,void*s){bound=s;return 0;}
static void reset(void){slot=0;bound=&back;for(int i=0;i<5;i++){u32 w=i==4?960:1921,h=i==4?540:1081;oldT[i]=(Obj){tv,1,{21,1,1,0,0,0,w,h},&oldS[i]};oldS[i]=(Obj){sv,1,{21,1,1,0,0,0,w,h}};newT[i].refs=newS[i].refs=0;native[i]=(ScenePair){&oldT[i],&oldS[i]};}}
static void unchanged(void){for(int i=0;i<5;i++)HOST_CHECK(native[i].texture==&oldT[i]&&native[i].surface==&oldS[i]&&oldT[i].refs==1&&oldS[i].refs==1&&!newT[i].refs&&!newS[i].refs);HOST_CHECK(dev.refs==1&&depth.refs==1&&factory.refs==1&&back.refs==1);}
int main(void){
 dv[2]=release;dv[6]=get_factory;dv[8]=mode;dv[9]=creation;dv[18]=get_back;dv[23]=create;dv[37]=set_target;dv[38]=get_target;dv[40]=get_depth;fv[2]=release;fv[10]=format;fv[12]=depth_match;sv[2]=release;sv[3]=owner;sv[12]=desc;tv[2]=release;tv[3]=owner;tv[17]=level_desc;tv[18]=level_surface;render_device=&dev;
 for(int i=1;i<=4;i++){reset();fault=i;HOST_CHECK(!scene_promote_family(&dev));unchanged();}
 for(int f=10;f<=40;f+=10)for(int i=0;i<5;i++){reset();fault=f+i;HOST_CHECK(!scene_promote_family(&dev));unchanged();}
 fault=0;reset();bound=&oldS[2];HOST_CHECK(!scene_promote_family(&dev));unchanged();reset();native[2].surface=&oldS[1];HOST_CHECK(!scene_promote_family(&dev));native[2].surface=&oldS[2];unchanged();reset();render_scene_open=1;HOST_CHECK(!scene_promote_family(&dev));unchanged();render_scene_open=0;
 reset();HOST_CHECK(scene_promote_family(&dev)&&slot==5);for(int i=0;i<5;i++)HOST_CHECK(native[i].texture==&newT[i]&&native[i].surface==&newS[i]&&!oldT[i].refs&&!oldS[i].refs&&newT[i].refs==1&&newS[i].refs==1);
 HOST_CHECK(dev.refs==1&&depth.refs==1&&factory.refs==1&&back.refs==1);HOST_CHECK(hook_scene_precision_bind(&dev,0,native[0].surface)==0&&bound==native[0].surface);HOST_CHECK(hook_scene_precision_exit(&dev,0,&back)==0&&bound==&back);
 printf("28 transactions: 27 rejected without mutation, 1 five-pair commit; %d candidate allocation calls, balanced references PASS\n",creates);
}
'''
# Replace relational comparison between unrelated arrays with equality checks.
body=body.replace('if(o>=newT&&o<newT+5&&fault==20+(int)(o-newT))return -1;', 'for(int i=0;i<5;i++)if(o==&newT[i]&&fault==20+i)return -1;')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);c=p/'test.c';c.write_text(head+src+body);subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(c),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
if '--exe' in sys.argv:
 b=Path(sys.argv[sys.argv.index('--exe')+1]).read_bytes();pe=struct.unpack_from('<I',b,0x3c)[0];sec=pe+24+struct.unpack_from('<H',b,pe+20)[0];sections=[struct.unpack_from('<8s4I',b,sec+i*40) for i in range(struct.unpack_from('<H',b,pe+6)[0])];profile=Path('profiles/aoti_offline.h').read_text();names=re.findall(r'#define PSU_SCENE_(\w+)_SIG ',profile)
 for name in names:
  a=int(re.search(r'#define PSU_SCENE_'+name+r'_SITE (0x[0-9a-fA-F]+)',profile)[1],16)-0x400000;expected=bytes(int(x,16) for x in re.search(r'#define PSU_SCENE_'+name+r'_SIG \{([^}]+)\}',profile)[1].split(','));assert any(va<=a and a+len(expected)<=va+rs and b[raw+a-va:raw+a-va+len(expected)]==expected for _,vs,va,rs,raw in sections),name
 print(f'{len(names)} original instruction spans PASS')
