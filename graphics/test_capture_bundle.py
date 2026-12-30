"""Execute the actual freestanding ZIP writer on host, check with Python zipfile."""
from pathlib import Path
import tempfile,subprocess,zipfile,random,os
root=Path(__file__).resolve().parent
source=(root/'modules/graphics_capture_bundle.inc').read_text().split('/* Capture the game backbuffer')[0]
completion=(root/'modules/graphics_capture_bundle.inc').read_text().split('static void g_bundle_complete(void)')[1]
source=source.replace('#include "zip_deflate.inc"',(root/'modules/zip_deflate.inc').read_text())
head=r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <unistd.h>
#include <string.h>
typedef uint32_t u32;typedef unsigned char u8;typedef void* HANDLE;
static int fail_write,fail_close;
static HANDLE output_handle;
static unsigned output_closes;
static unsigned writes;
static const char *blocked_path;
static char g_log_path[360],g_ini_path[360];
static char *put(char *p,const char *s){while(*s)*p++=*s++;return p;}
static void g_emit(char *b,char *p){*p=0;puts(b);}
static void g_msg(const char *s){puts(s);}
static HANDLE CreateFileA(const char*p,u32 access,u32 share,void*a,u32 mode,u32 flags,void*b){if(blocked_path&&!strcmp(p,blocked_path))return (HANDLE)-1;FILE*f=fopen(p,mode==1?"wbx":"rb");if(f&&mode==1)output_handle=f;return f?f:(HANDLE)-1;}
static int ReadFile(HANDLE f,void*p,u32 n,u32*g,void*x){*g=fread(p,1,n,f);return !ferror(f);}
static int WriteFile(HANDLE f,const void*p,u32 n,u32*g,void*x){if(fail_write&&++writes>=(unsigned)fail_write){*g=0;return 0;}*g=fwrite(p,1,n,f);return *g==n;}
static int CloseHandle(HANDLE f){int output=f==output_handle;if(output){output_handle=0;output_closes++;}int ok=fclose(f)==0;return ok&&!(output&&fail_close);}
static void DeleteFileA(const char*p){unlink(p);}
static HANDLE GetProcessHeap(void){return 0;}
static void*HeapAlloc(HANDLE h,u32 flags,u32 n){return malloc(n);}
static void HeapFree(HANDLE h,u32 flags,void*p){free(p);}
'''
main=r'''
int main(void){const char*paths[]={"capture.raw","session.raw","config.raw","missing.raw","a.raw","b.raw","c.raw","d.raw","ao.raw","filtered.raw","material0.raw","material1.raw"};const char*names[]={"capture.log","session.log","psu-graphics.ini","frame.png","a.png","b.png","c.png","depthnormals.dds","ao-raw.png","ao-filtered.png","material-baseline.png","material-ambient-ao.png"};
 HOST_CHECK(gz_bundle("result.zip",paths,names,12,1u<<3));HOST_CHECK(!gz_bundle("result.zip",paths,names,12,1u<<3));
 writes=0;fail_write=1;HOST_CHECK(!gz_bundle("failure.zip",paths,names,12,1u<<3));HOST_CHECK(access("failure.zip",F_OK)!=0);HOST_CHECK(access(paths[0],F_OK)==0);
 writes=0;fail_write=5;HOST_CHECK(!gz_bundle("late_failure.zip",paths,names,12,1u<<3));HOST_CHECK(access("late_failure.zip",F_OK)!=0);HOST_CHECK(access(paths[0],F_OK)==0);
 fail_write=0;paths[0]="missing.raw";HOST_CHECK(!gz_bundle("missing.zip",paths,names,12,1u<<3));HOST_CHECK(access("missing.zip",F_OK)!=0);
 paths[0]="capture.raw";blocked_path="a.raw";
 HOST_CHECK(!gz_bundle("blocked.zip",paths,names,12,1u<<3));HOST_CHECK(access("blocked.zip",F_OK)!=0);HOST_CHECK(access("a.raw",F_OK)==0);
 /* Exercise the actual completion path: a previously exported image is
    temporarily unreadable. No raw file may be removed. */
 strcpy(g_bundle_path,"complete.zip");strcpy(g_capture_path,"capture.raw");
 strcpy(g_log_path,"absent.log");strcpy(g_ini_path,"absent.ini");
 strcpy(g_compare_paths[0],"a.raw");strcpy(g_picture_path,"b.raw");
 g_compare_ok=1;g_picture_ok=1;
 g_bundle_complete();HOST_CHECK(access("complete.zip",F_OK)!=0);HOST_CHECK(access("capture.raw",F_OK)==0);HOST_CHECK(access("a.raw",F_OK)==0);HOST_CHECK(access("b.raw",F_OK)==0);
 blocked_path=0;fail_close=1;unsigned before=output_closes;
 g_bundle_complete();HOST_CHECK(output_closes==before+1);HOST_CHECK(!output_handle);HOST_CHECK(access("capture.raw",F_OK)==0);HOST_CHECK(access("a.raw",F_OK)==0);HOST_CHECK(access("b.raw",F_OK)==0);HOST_CHECK(access("complete.zip",F_OK)!=0);
 fail_close=0;before=output_closes;g_bundle_complete();HOST_CHECK(output_closes==before+1);HOST_CHECK(!output_handle);HOST_CHECK(access("complete.zip",F_OK)==0);HOST_CHECK(access("capture.raw",F_OK)!=0);HOST_CHECK(access("a.raw",F_OK)!=0);HOST_CHECK(access("b.raw",F_OK)==0);
 return 0;}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'test.c').write_text(head+source+'static void g_bundle_complete(void)'+completion+main);subprocess.run([os.environ.get('CC','cc'),'-O2',str(p/'test.c'),'-o',str(p/'test')],check=True)
 inputs={'capture.raw':bytes(range(256))*1101,'session.raw':b'session log\r\n','config.raw':b'','a.raw':b'a','b.raw':b'b','c.raw':b'c','d.raw':b'DDS '+random.Random(42).randbytes(65536)+b'\x00'*65536+bytes(range(256))*257,'ao.raw':b'raw','filtered.raw':b'filtered','material0.raw':b'baseline','material1.raw':b'ambient AO'}
 for name,data in inputs.items():(p/name).write_bytes(data)
 subprocess.run([str(p/'test')],cwd=p,check=True)
 with zipfile.ZipFile(p/'result.zip') as z:
  assert z.testzip() is None;assert z.namelist()==['capture.log','session.log','psu-graphics.ini','a.png','b.png','c.png','depthnormals.dds','ao-raw.png','ao-filtered.png','material-baseline.png','material-ambient-ao.png']
  for n,v in zip(z.namelist(),inputs.values()):
   assert z.read(n)==v
   assert z.getinfo(n).compress_type==(zipfile.ZIP_STORED if n.endswith(".png") else zipfile.ZIP_DEFLATED)
  assert z.getinfo("capture.log").compress_size < 0.1*len(inputs["capture.raw"])
 with zipfile.ZipFile(p/'complete.zip') as z:
  assert z.testzip() is None;assert z.namelist()==['capture.log','original.png']
  assert z.read('capture.log')==inputs['capture.raw'];assert z.read('original.png')==inputs['a.raw']
print('Capture ZIP: multi-chunk CRC, descriptors, optional missing screenshot, collision, required-input failure, output close failure and selective cleanup PASS')
