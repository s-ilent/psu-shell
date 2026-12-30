"""Exercise actual capture log write and completion logic with Win32 fault results."""
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent / 'tools'))
from source_slice import declaration_range

source = (ROOT / 'modules/graphics_port.inc').read_text()
head = r'''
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
typedef uint32_t u32;
typedef void* HANDLE;
static HANDLE g_capture_file;
static int g_capture_io_failed, gp_paths_ok;
static char g_log_path[32];
static u32 error, writes, closes, bundles, reports, fallback, mode, fail_close;
static u32 GetLastError(void){return error;}
static void SetLastError(u32 e){error=e;}
static HANDLE CreateFileA(const char*p,u32 a,u32 b,void*c,u32 d,u32 e,void*f){return (HANDLE)-1;}
static int WriteFile(HANDLE f,const void*p,u32 n,u32*out,void*unused){
    HOST_CHECK(f==g_capture_file && n==16 && !memcmp(p,"[graphics] abc\r\n",16));
    writes++;error=55;
    if(mode==1)return 0;
    *out=mode==2?n-1:n;return 1;
}
static int CloseHandle(HANDLE f){HOST_CHECK(f==g_capture_file);closes++;return !fail_close;}
static char last_debug[64];
static void OutputDebugStringA(const char*s){fallback++;strncpy(last_debug,s,sizeof last_debug-1);last_debug[sizeof last_debug-1]=0;}
static void g_msg(const char*s){HOST_CHECK(!g_capture_file && strstr(s,"preserving raw files"));reports++;}
static void g_bundle_complete(void){HOST_CHECK(!g_capture_file && !g_capture_io_failed);bundles++;}
'''
log = (ROOT.parent / 'core/log.inc').read_text()
emit = declaration_range(source, 'static void g_emit(', 'static void g_msg(')
finish = declaration_range(source, 'static void g_capture_end_file(', 'static void g_capture_start(')
body = r'''
static void run_case(void){char b[8]="abc";g_emit(b,b+3);HOST_CHECK(error==123);}
int main(void){
    for(unsigned complete=0;complete<=1;complete++)
    for(unsigned first=0;first<=2;first++)
    for(unsigned second=0;second<=2;second++)
    for(unsigned close_fail=0;close_fail<=1;close_fail++){
        g_capture_io_failed=0;g_capture_file=(HANDLE)1;
        writes=closes=bundles=reports=0;error=123;fail_close=close_fail;
        mode=first;run_case();mode=second;run_case();
        unsigned failed=first||second||close_fail;
        g_capture_end_file(complete);
        HOST_CHECK(writes==2&&closes==1&&!g_capture_file);
        HOST_CHECK(g_capture_io_failed==(int)failed);
        HOST_CHECK(reports==failed&&bundles==(complete&&!failed));
        g_capture_end_file(1);HOST_CHECK(closes==1&&bundles==(complete&&!failed));
    }
    error=123;g_capture_io_failed=0;run_case();HOST_CHECK(fallback==1&&!g_capture_io_failed&&!strcmp(last_debug,"[graphics] abc\r\n"));
    puts("36 write/short-write/close/abort combinations; latch, no double close, fallback and GetLastError PASS");
}
'''
with tempfile.TemporaryDirectory() as directory:
    c = Path(directory) / 'capture.c'
    exe = Path(directory) / 'capture'
    c.write_text(head + log + emit + finish + body)
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c99', '-O2',
                    *shlex.split(os.environ.get('CFLAGS', '')), str(c), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
