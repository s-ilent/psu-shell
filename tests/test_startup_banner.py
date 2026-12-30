"""Run the actual banner formatting and logging sink under ASan/UBSan.
Also demonstrate v0.30's overflow separately when a prior source path is provided.
No Windows game or DirectInput execution is simulated here.
"""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess, tempfile, os, sys
from source_slice import declaration_start

ROOT=_REPO_ROOT
head=r'''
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
#include <string.h>
typedef uint32_t u32;typedef void *HANDLE;
static unsigned outputs,writes,closes;static u32 last_error=0x1234;
static char captured[16384];
static u32 GetLastError(void){return last_error;}
static void SetLastError(u32 n){last_error=n;}
static void OutputDebugStringA(const char *s){HOST_CHECK(strlen(s)<sizeof captured);strcpy(captured,s);outputs++;last_error=1;}
static HANDLE CreateFileA(const char *a,u32 b,u32 c,void*d,u32 e,u32 f,void*g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;last_error=2;return (void*)1;}
static int WriteFile(HANDLE h,const void *p,u32 n,u32 *written,void*o){(void)h;(void)o;HOST_CHECK(n==strlen(captured));HOST_CHECK(!memcmp(p,captured,n));*written=n;writes++;last_error=3;return 1;}
static int CloseHandle(HANDLE h){(void)h;closes++;last_error=4;return 1;}
static int status,announced;static u32 failed_address;
static u32 plan_failure_address(void){return failed_address;}
#define RADAR_REFINEMENT 1
#define WORLD_REFINEMENT 1
#define WORLD_LABELS 1
#define EXPERIMENT 13
'''
main=r'''
int main(void){
    int states[]={1,-1,-2,-3};
    const char *messages[]={"hooks installed; profile=" FORCE_PROFILE,"unsupported executable/signature; no hooks installed","hook installation failed; rolled back","hook installation failed; rollback incomplete"};
    for(int i=0;i<4;i++)for(int j=0;j<2;j++){
        char expected[16384];unsigned prior=outputs;
        status=states[i];announced=0;failed_address=j?0xffffffff:0;
        snprintf(expected,sizeof expected,"[install] PSU UI trace v0.46: %s; build=%s%s\r\n",messages[i],PSU_PROFILE_NAME,j?" failure_address=0xFFFFFFFF":"");
        announce();HOST_CHECK(!strcmp(captured,expected));HOST_CHECK(outputs==prior+1&&writes==outputs&&closes==outputs);HOST_CHECK(last_error==0x1234);
        announce();HOST_CHECK(outputs==prior+1);
    }
    puts("8 startup status/address cases and duplicate suppression PASS");
    /* Exercise all appenders and CRLF/NUL sink with deliberately undersized
       buffers; verify every guard byte, not just the output text. */
    const char expected[]="prefix:0xFFFFFFFF4294967295,abcdefghijklmnopqrstuvwxyz";
    const char tag[]="[ui] ";
    for(u32 cap=3;cap<=128;cap++){
        char storage[160],*line=storage+8,*p=line;memset(storage,0x5a,sizeof storage);captured[0]=0;
        const char *limit=line+cap-3;
        p=put(p,limit,"prefix:");p=hex(p,limit,0xffffffff);p=dec(p,limit,0xffffffff);
        p=put_char(p,limit,',');p=put(p,limit,"abcdefghijklmnopqrstuvwxyz");
        u32 n=cap-3;if(n>strlen(expected))n=strlen(expected);
        HOST_CHECK(p==line+n);emit("ui",line,p,cap);
        char want[160];u32 out=0;
        if(cap>=8){u32 m=cap-8;if(m>strlen(expected))m=strlen(expected);memcpy(want,tag,5);memcpy(want+5,expected,m);out=5+m;want[out]='\r';want[out+1]='\n';want[out+2]=0;}else want[0]=0;
        HOST_CHECK(!strcmp(captured,want));
        for(u32 i=0;i<8;i++)HOST_CHECK(storage[i]==0x5a);
        for(u32 i=8+cap;i<sizeof storage;i++)HOST_CHECK(storage[i]==0x5a);
        HOST_CHECK(last_error==0x1234);
    }
    puts("126 bounded logger capacity cases PASS");return 0;
}
'''
def extract(path):
    s=path.read_text();end=s.index('static __declspec(noinline) void __cdecl log_screen');
    if '/* Size the banner' not in s or not (path.parent.parent/'core/log.inc').exists():
        return s[declaration_start(s, 'static char *put('):end]
    log=(path.parent.parent/'core/log.inc').read_text();return log[declaration_start(log, 'static char *put('):]+s[s.index('/* Size the banner'):end]
def run(path, profile, build, body, expect_failure=False):
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'banner.c';p.write_text(head+f'\n#define FORCE_PROFILE "{profile}"\n#define PSU_PROFILE_NAME "{build}"\n'+extract(path)+body)
        exe=p.with_suffix('');subprocess.run([os.environ.get('SAN_CC','clang'),'-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer',str(p),'-o',str(exe)],check=True)
        if expect_failure:
            r=subprocess.run([str(exe)],capture_output=True,text=True);assert r.returncode!=0 and 'stack-buffer-overflow' in r.stderr,r.stderr;print('v0.30 original announce: ASan stack-buffer-overflow reproduced')
        else:subprocess.run([str(exe)],check=True)
if len(sys.argv)>1:
    run(Path(sys.argv[1]),'unified','aoti-offline-reference','int main(void){status=1;announce();return 0;}',True)
for profile,build in [('unified','aoti-offline-reference'),('p'*1024,'b'*1024)]:
    run(ROOT/'modules/screen_trace.inc',profile,build,main)
