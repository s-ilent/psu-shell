"""Actual observer and native adapter code with mocked COM; optional PE verification."""
import _repo  # Shared tool import paths
from pathlib import Path
import subprocess,tempfile,json,sys
from inspect_build import PE
rows=json.loads(Path('evidence/input-aoti-offline.json').read_text())['sites']
assert len(rows)==23 and sum(r['patch'] for r in rows)==11
for path in sys.argv[1:]:
 p=PE(path)
 for r in rows:assert p.read(int(r['va'],16),r['length'])==bytes.fromhex(r['original_hex']),r['name']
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
#define HOST_TEST
static int capture;
#define INPUT_CAPTURE_REQUESTED() capture
#define COUNT(a) (sizeof(a)/sizeof(*(a)))
static char *put(char*p,const char*e,const char*s){return p;}
static char *dec(char*p,const char*e,u32 v){return p;}
static char *hex(char*p,const char*e,u32 v){return p;}
static void emit(const char* area, char*a, char*b, u32 n){}
static int native_factory(HANDLE,u32,const void*,void**,void*);
#define INPUT_NATIVE_FACTORY native_factory
'''
body=r'''
static void *ft[5],*dt[10];static void **factory=ft,**mouse=dt,**keyboard=dt,**joystick=dt;
static void *next_device;static int result;static unsigned calls,n,secondary,enum_calls;static int mouse_buttons;static InputEvent events[32];static unsigned char guid[16],buffer[272];
static void observe(const InputEvent *e,void*c){HOST_CHECK(c==(void*)1&&n<COUNT(events));events[n++]=*e;HOST_CHECK(!input_subscribe(observe,0));}
static void other(const InputEvent*e,void*c){HOST_CHECK(c==(void*)2&&n&&events[n-1].event==e->event);secondary++;}
static int native_factory(HANDLE h,u32 v,const void*g,void**out,void*outer){HOST_CHECK(h==(void*)7&&v==0x800&&g==guid&&!outer);calls++;if(result>=0)*out=&factory;return result;}
static int create(void*f,const void*g,void**out,void*outer){HOST_CHECK(f==&factory&&g==guid&&!outer);calls++;if(result>=0)*out=next_device;return result;}
static int enum_cb(const void*d,void*c){HOST_CHECK(d==guid&&c==(void*)9);enum_calls++;return 0;}
static int enumerate(void*f,u32 t,InputEnumCallback cb,void*c,u32 flags){HOST_CHECK(f==&factory&&t==4&&cb==enum_cb&&c==(void*)9&&flags==1&&events[n-1].event==INPUT_BEFORE_ENUM);calls++;HOST_CHECK(!cb(guid,c));return result;}
static int state(void*d,u32 size,void*b){HOST_CHECK((d==&mouse&&size==20)||(d==&joystick&&size==272));HOST_CHECK(b==buffer);calls++;if(!result){memset(b,0x5a,size);if(d==&mouse&&mouse_buttons)memset((unsigned char*)b+12,mouse_buttons==1?0x80:0,8);}return result;}
static u32 release(void*d){HOST_CHECK(events[n-1].object==d&&(events[n-1].event==INPUT_BEFORE_DEVICE_RELEASE||events[n-1].event==INPUT_FACTORY_RELEASE));calls++;return 7;}
int main(void){void*out=(void*)42;ft[2]=release;ft[3]=create;ft[4]=enumerate;dt[2]=release;dt[9]=state;
 HOST_CHECK(!input_subscribe(0,0));HOST_CHECK(input_subscribe(observe,(void*)1));HOST_CHECK(!input_subscribe(observe,(void*)1));HOST_CHECK(input_subscribe(other,(void*)2));
 result=-1;HOST_CHECK(hook_input_factory((void*)7,0x800,guid,&out,0)==-1&&out==(void*)42&&!events[0].object);HOST_CHECK(!input_subscribe(other,0));
 for(unsigned i=0;i<1000;i++){n=0;result=0;
 HOST_CHECK(!hook_input_factory((void*)7,0x800,guid,&out,0)&&out==&factory&&events[0].event==INPUT_FACTORY);
 next_device=&mouse;HOST_CHECK(!hook_input_mouse_create(&factory,guid,&out,0)&&out==&mouse&&events[1].kind==INPUT_MOUSE);
 next_device=&keyboard;HOST_CHECK(!hook_input_keyboard_create(&factory,guid,&out,0)&&out==&keyboard&&events[2].kind==INPUT_KEYBOARD);
 HOST_CHECK(!hook_input_enum(&factory,4,enum_cb,(void*)9,1)&&events[3].event==INPUT_BEFORE_ENUM&&events[4].event==INPUT_AFTER_ENUM);
 next_device=&joystick;HOST_CHECK(!hook_input_joystick_create(&factory,guid,&out,0)&&out==&joystick&&events[5].kind==INPUT_JOYSTICK);
 HOST_CHECK(!hook_input_mouse_state(&mouse,20,buffer)&&events[6].data==buffer&&events[6].size==20&&buffer[0]==0x5a);
 HOST_CHECK(!hook_input_joystick_state(&joystick,272,buffer)&&events[7].data==buffer&&events[7].size==272&&buffer[271]==0x5a);
 result=(int)0x8007001e;HOST_CHECK(hook_input_joystick_state(&joystick,272,buffer)==result&&!events[8].data&&!events[8].size&&events[8].result==result);
 out=(void*)42;HOST_CHECK(hook_input_joystick_create(&factory,guid,&out,0)==result&&out==(void*)42&&!events[9].object);
 HOST_CHECK(hook_input_mouse_release(&mouse)==7&&events[10].kind==INPUT_MOUSE);
 HOST_CHECK(hook_input_keyboard_release(&keyboard)==7&&events[11].kind==INPUT_KEYBOARD);
 HOST_CHECK(hook_input_joystick_release(&joystick)==7&&events[12].kind==INPUT_JOYSTICK);
 HOST_CHECK(hook_input_factory_release(&factory)==7&&events[13].event==INPUT_FACTORY_RELEASE&&n==14);
 }
 HOST_CHECK(calls==13001&&secondary==14001&&enum_calls==1000);
 n=0;result=0;capture=1;mouse_buttons=1;HOST_CHECK(!hook_input_mouse_state(&mouse,20,buffer));for(unsigned i=0;i<20;i++)HOST_CHECK(!buffer[i]);HOST_CHECK(events[0].data==buffer&&events[0].size==20);
 HOST_CHECK(!hook_input_joystick_state(&joystick,272,buffer)&&buffer[271]==0x5a);capture=0;
 HOST_CHECK(!hook_input_mouse_state(&mouse,20,buffer)&&buffer[0]==0x5a&&!buffer[12]&&input_mouse_capture.wait_neutral);
 result=-1;HOST_CHECK(hook_input_mouse_state(&mouse,20,buffer)==-1&&!events[n-1].data&&input_mouse_capture.wait_neutral);
 mouse_buttons=2;result=0;HOST_CHECK(!hook_input_mouse_state(&mouse,20,buffer)&&!input_mouse_capture.wait_neutral);
 mouse_buttons=1;HOST_CHECK(!hook_input_mouse_state(&mouse,20,buffer)&&buffer[12]==0x80);
 HOST_CHECK(calls==13007&&secondary==14007);printf("1000 cycles, %u native forwards, %u ordered events per observer PASS\n",calls,secondary);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text(head+'\n#include "'+str(Path('core/input_lifecycle.inc').resolve())+'"\n#include "'+str(Path('modules/input_lifecycle.inc').resolve())+'"\n'+body)
 subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(p/'t.c'),'-o',str(p/'t')],check=True)
 subprocess.run([str(p/'t')],check=True)
print(f'{len(rows)} native signature records; {len(sys.argv)-1} executable comparisons PASS')
