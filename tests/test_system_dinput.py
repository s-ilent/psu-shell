"""Factory forwarding, Unicode path bounds, failed export cleanup, retry/cache."""
import _repo  # Shared tool import paths
from pathlib import Path
import tempfile,subprocess
s=Path('core/system_dinput.inc').read_text()+Path('modules/proxy.inc').read_text().split('BOOL WIN DllMain')[0]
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
#include <string.h>
#include <stdio.h>
#define WIN
#define COUNT(a) (sizeof(a)/sizeof(*(a)))
typedef uint32_t u32;typedef void *HANDLE;
static unsigned mode,dirs,loads,lookups,frees,calls;
static u32 GetSystemDirectoryW(unsigned short *p,u32 cap){dirs++;if(mode==0)return 0;if(mode==1)return cap;if(mode==2)return cap-2;p[0]='C';p[1]=':';p[2]='\\';p[3]=0x65e5;p[4]=0;return 4;}
static HANDLE LoadLibraryW(const unsigned short *p){static const unsigned short expected[]={'C',':','\\',0x65e5,'\\','d','i','n','p','u','t','8','.','d','l','l',0};HOST_CHECK(!memcmp(p,expected,sizeof(expected)));loads++;return mode==3?0:(void*)1;}
static long actual(HANDLE h,u32 v,const void *iid,void **out,void *outer){HOST_CHECK(h==(void*)2&&v==0x800&&iid==(void*)3&&outer==(void*)4);*out=(void*)5;calls++;return -123;}
static void *GetProcAddress(HANDLE h,const char*n){HOST_CHECK(h==(void*)1&&!strcmp(n,"DirectInput8Create"));lookups++;return mode==4?0:(void*)actual;}
static int FreeLibrary(HANDLE h){HOST_CHECK(h==(void*)1);frees++;return 1;}
/* Match the proxy's existing startup-banner policy. */
typedef uint8_t u8;
#include "profiles/selected.h"
#include "core/feature_ids.h"
#include "profiles/executable_identity.h"
static PsuExecutable active_executable;
static int status;
static unsigned banners, feature_banners;
static void announce(void){++banners;} static void announce_features(void){++feature_banners;}
'''
main=r'''
int main(void){void *out=0;
for(mode=0;mode<5;mode++){HOST_CHECK(ProxyDirectInput8Create((void*)2,0x800,(void*)3,&out,(void*)4)==0x80004005L);HOST_CHECK(!out);}
HOST_CHECK(dirs==5&&loads==2&&lookups==1&&frees==1&&!calls);
for(mode=5;mode<1005;mode++){HOST_CHECK(ProxyDirectInput8Create((void*)2,0x800,(void*)3,&out,(void*)4)==-123&&out==(void*)5);}
HOST_CHECK(dirs==6&&loads==3&&lookups==2&&frees==1&&calls==1000);
HOST_CHECK(banners==1005&&feature_banners==1005);
active_executable=PSU_EXEC_PSUC;status=1;
HOST_CHECK(ProxyDirectInput8Create((void*)2,0x800,(void*)3,&out,(void*)4)==-123);
HOST_CHECK(banners==1005&&feature_banners==1006);
status=-1;HOST_CHECK(ProxyDirectInput8Create((void*)2,0x800,(void*)3,&out,(void*)4)==-123);
HOST_CHECK(banners==1006&&feature_banners==1007);puts("5 failure/retry cases and 1000 forwarded calls PASS");}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text(head+s+main);subprocess.run(['cc','-O2','-fsanitize=undefined','-I',str(Path.cwd()),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
