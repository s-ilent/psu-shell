"""Run the actual turbo wrapper with a mock HWND, key state and native pacer."""
import _repo  # Shared tool import paths
from pathlib import Path
import tempfile, subprocess
s=Path('core/input_focus.inc').read_text()+Path('core/timing.inc').read_text()+Path('modules/turbo.inc').read_text()
s=s.replace('(volatile TimingTick*)PSU_TURBO_INTERVAL','&interval_storage').replace('(volatile TimingTick*)PSU_TIMING_COUNTER','&counter_storage').replace('(volatile TimingTick*)PSU_TIMING_FREQUENCY','&frequency_storage').replace('*(HANDLE volatile*)PSU_GAME_HWND','window').replace('((void(__cdecl*)(void))PSU_TURBO_PACER)()','native_pacer()')
head=r'''#include <assert.h>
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
#define WIN
#define __cdecl
#define HANDLE void*
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
typedef unsigned u32;
#define FEATURE_TURBO 2
#define FEATURE_TIMING 4
static u32 enabled=4;
static int feature_enabled(u32 id){return (enabled&(1u<<id))!=0;}
static volatile unsigned long long counter_storage,frequency_storage=10000000;
static volatile unsigned long long interval_storage;
static unsigned long long observed;
static void *window=(void*)1,*focus=(void*)1;
static short held;
static int calls,logs,available,queries;
static short key(int k){HOST_CHECK(k==0x78);queries++;return held;}
static void *front(void){return focus;}
static void *GetModuleHandleA(const char*s){return available?(void*)1:0;}
static void *GetProcAddress(void *a,const char*s){return !strcmp(s,"GetAsyncKeyState")?(void*)key:(void*)front;}
static char *put(char *p,const char *end,const char*s){while(p<end&&*s)*p++=*s++;return p;}
static char *put_char(char*p,const char*end,char c){if(p<end)*p++=c;return p;}
static char *hex(char*p,const char*end,u32 n){return p;}
static char *dec(char*p,const char*end,u32 n){return p;}
static void emit(const char* area, char *a, char*b, unsigned n){logs++;}
static void native_pacer(void){observed=interval_storage;calls++;counter_storage+=observed;}
'''
main=r'''int main(void){
held=(short)0x8000;HOST_CHECK(!input_foreground_key(window,0x78));available=1;HOST_CHECK(input_foreground_key(window,0x78));held=1;HOST_CHECK(!input_foreground_key(window,0x78));HOST_CHECK(!input_foreground_key(0,0x78));focus=(void*)2;int before=queries;HOST_CHECK(!input_foreground_key(window,0x78)&&queries==before);
/* Raw held-key observation stays distinct from the foreground gate. */
held=(short)0x8000;HOST_CHECK(input_key_down(0x78)&&queries==before+1);held=1;HOST_CHECK(!input_key_down(0x78));
for(unsigned i=0;i<1000;i++){
 interval_storage=100003+i;held=0;focus=window;hook_turbo_pacer();HOST_CHECK(observed==100003+i&&interval_storage==100003+i);
 held=(short)0x8000;hook_turbo_pacer();HOST_CHECK(observed==(100003+i)/4&&interval_storage==100003+i);
 focus=(void*)2;hook_turbo_pacer();HOST_CHECK(observed==100003+i&&interval_storage==100003+i);
}
HOST_CHECK(calls==3000&&logs==2000);HOST_CHECK(turbo_interval(0,1,1)==0&&turbo_interval(3,1,1)==3&&turbo_interval(0xffffffffffffffffULL,1,1)==0xffffffffffffffffULL);
HOST_CHECK(turbo_interval(100,0,1)==100&&turbo_interval(100,1,0)==100);puts("3000 mocked pacing calls, focus/key transitions and interval restoration PASS");}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(head+s+main)
 subprocess.run(['cc','-O2','-fsanitize=undefined',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
