from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parent
src='''#include <stdint.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
typedef uint32_t u32;
#include "modules/graphics_capture_modes.inc"
int main(void){for(u32 e=0;e<2;e++)for(u32 d=0;d<3;d++)for(u32 b=0;b<3;b++){
GCaptureModes c={0};u32 en=e,dbg=d,bloom=b;gcm_begin(&c,&en,&dbg,&bloom);HOST_CHECK(c.active&&en==0&&dbg==0&&bloom==1);
for(u32 step=1;step<4;step++){gcm_select(step,&en,&dbg,&bloom);HOST_CHECK(en==1&&dbg==step-1&&bloom==1);}
gcm_end(&c,&en,&dbg,&bloom);HOST_CHECK(!c.active&&en==e&&dbg==d&&bloom==b);gcm_end(&c,&en,&dbg,&bloom);HOST_CHECK(en==e&&dbg==d&&bloom==b);}return 0;}'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/'t.c').write_text(src);subprocess.run(['cc','-O2','-I',str(root),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('Comparison capture: all 18 starting mode combinations, four frame transitions and restoration PASS')
