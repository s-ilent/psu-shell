"""Exercise actual C snapshot/overlay gating with mocked events; no D3D/ImGui execution."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
root=_REPO_ROOT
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
#include <stdlib.h>
#include <string.h>
typedef uint32_t u32;typedef uint8_t u8;
#define HOST_TEST 1
#define COUNT(a) (sizeof(a)/sizeof(*(a)))
'''
body=r'''
int main(void){
    unsigned int flags=0;const char*cfg="[Features]\nDebugOverlay=1\nUI=0\nTurbo=0\nModernControllers=0\n";
    HOST_CHECK(parse_config(cfg,strlen(cfg),&flags)&&flags==(1u<<FEATURE_DEBUG));
    for(u32 mask=0;mask<128;mask++){
        HOST_CHECK(config_effective_features(mask,0)==mask);
        HOST_CHECK(config_effective_features(mask,1)==((mask&64)?mask|24|(1u<<FEATURE_GRAPHICS)|(1u<<FEATURE_LIVE_GRAPHICS_TEST)|((mask&2)?(1u<<FEATURE_LIVE_UI_TEST):0):mask));
    }
    HOST_CHECK(!parse_config("[Features]\nDebugOverlay=2\n",26,&flags));
    DebugMonitor sample={0};
    for(int j=0;j<=30;j++)debug_rate_observe(&sample,100+j*100,6000,1);
    HOST_CHECK(sample.snapshot.present_sample_successes==30&&sample.snapshot.present_sample_elapsed==3000&&sample.snapshot.present_sample_frequency==6000);
    for(int j=1;j<=30;j++)debug_rate_observe(&sample,3100+j*100,6000,j%2);
    HOST_CHECK(sample.snapshot.present_sample_successes==15&&sample.snapshot.present_sample_elapsed==3000);
    debug_rate_observe(&sample,13000,6000,1);HOST_CHECK(!sample.snapshot.present_sample_elapsed);
    debug_rate_observe(&sample,100,6000,1);HOST_CHECK(!sample.snapshot.present_sample_elapsed);
    debug_rate_observe(&sample,200,0,1);HOST_CHECK(!sample.rate_started);
    DebugMonitor hist={0};
    for(int j=0;j<=200;j++)debug_rate_observe(&hist,100+j*100,6000,1);
    HOST_CHECK(hist.snapshot.history_count==96&&hist.snapshot.history_next==200%96);
    for(int j=0;j<96;j++)HOST_CHECK(hist.snapshot.present_ms[j]>16.66f&&hist.snapshot.present_ms[j]<16.68f);
    debug_rate_observe(&hist,20200,6000,0);debug_rate_observe(&hist,20300,6000,1);
    HOST_CHECK(hist.snapshot.history_next==200%96);
    debug_rate_observe(&hist,20400,6000,1);HOST_CHECK(hist.snapshot.history_next==201%96);
    debug_rate_observe(&hist,30000,6000,1);HOST_CHECK(!hist.snapshot.history_count&&!hist.snapshot.history_next);
    DebugMonitor m={0};RenderEvent e={0}; TimingEvent t={0}; InputEvent i={0};
    void *a=(void*)1,*b=(void*)2;e.device=a;e.generation=1;e.ready=1;e.event=RENDER_CREATED;
    HOST_CHECK(debug_render(&m,&e,0,1)==0&&m.device==a);
    e.event=RENDER_BEFORE_END;e.scene_open=1;
    /* DebugMonitor.mode replaces the old visible/interact_latched fields.
       Mode bits accumulate independently. Keys bits: 1 F10, 2 Ctrl, 4 Shift,
       8 Alt, 16 F11, 32 Escape. F10 cycles hidden -> workspace -> HUD ->
       hidden; F11 toggles the HUD bit; Escape hides everything. Modifier
       transitions alone never produce a shortcut edge. */
    HOST_CHECK(m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    /* F10 opens the workspace; holding F10 produces one edge only. */
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    for(int j=0;j<1000;j++)HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    /* F10 again: workspace -> HUD; F10 again: HUD -> hidden. */
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_HUD);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_HUD);
    HOST_CHECK(!debug_render(&m,&e,1,1)&&m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    /* F11 toggles only the HUD bit, including while the workspace is open. */
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(debug_render(&m,&e,16,1)==DEBUG_DRAW&&m.mode==(PSU_DEBUG_MODE_WORKSPACE|PSU_DEBUG_MODE_HUD));
    for(int j=0;j<100;j++)HOST_CHECK(debug_render(&m,&e,16,1)==DEBUG_DRAW&&m.mode==(PSU_DEBUG_MODE_WORKSPACE|PSU_DEBUG_MODE_HUD));
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(debug_render(&m,&e,16,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    /* Escape hides workspace+HUD at once and is itself edge-triggered. */
    HOST_CHECK(debug_render(&m,&e,16,1)==DEBUG_DRAW&&m.mode==(PSU_DEBUG_MODE_WORKSPACE|PSU_DEBUG_MODE_HUD));
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(!debug_render(&m,&e,32,1)&&m.mode==0);
    for(int j=0;j<100;j++)HOST_CHECK(!debug_render(&m,&e,32,1)&&m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    /* F11 from hidden shows only the HUD; another F11 hides it. */
    HOST_CHECK(debug_render(&m,&e,16,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_HUD);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(!debug_render(&m,&e,16,1)&&m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    /* Shift+F10 cycles the size only while debug UI is shown. */
    HOST_CHECK(!debug_render(&m,&e,5,1)&&m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    { unsigned size=m.snapshot.size_index;
      HOST_CHECK(debug_render(&m,&e,5,1)==DEBUG_DRAW&&m.snapshot.size_index==(size+1)%PSU_DEBUG_SIZES&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
      for(int j=0;j<100;j++)HOST_CHECK(debug_render(&m,&e,5,1)==DEBUG_DRAW&&m.snapshot.size_index==(size+1)%PSU_DEBUG_SIZES&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
      HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    }
    /* Ctrl+F10 cycles the page while shown and never changes the mode. */
    m.snapshot.page=0;
    for(u32 step=0;step<PSU_DEBUG_PAGES;step++){
        HOST_CHECK(debug_render(&m,&e,3,1)==DEBUG_DRAW&&m.snapshot.page==(step+1)%PSU_DEBUG_PAGES&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
        HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    }
    { unsigned page=m.snapshot.page;
      HOST_CHECK(debug_render(&m,&e,3,1)==DEBUG_DRAW&&m.snapshot.page==(page+1)%PSU_DEBUG_PAGES);
      HOST_CHECK(debug_render(&m,&e,3,1)==DEBUG_DRAW&&m.snapshot.page==(page+1)%PSU_DEBUG_PAGES);
      HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    }
    /* Hidden ignores both modifier chords; mode stays hidden. */
    HOST_CHECK(!debug_render(&m,&e,32,1)&&m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    { unsigned size=m.snapshot.size_index, page=m.snapshot.page;
      HOST_CHECK(!debug_render(&m,&e,5,1)&&m.snapshot.size_index==size&&m.mode==0);
      HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
      HOST_CHECK(!debug_render(&m,&e,3,1)&&m.snapshot.page==page&&m.mode==0);
      HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    }
    /* Focus loss: an unfocused press is ignored, and a key held across the
       transition must be released before it can fire. */
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(!debug_render(&m,&e,32,0)&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,32,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(!debug_render(&m,&e,16,0)&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,16,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(!debug_render(&m,&e,1,0)&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    HOST_CHECK(!debug_render(&m,&e,32,1)&&m.mode==0);
    HOST_CHECK(!debug_render(&m,&e,0,1)&&m.mode==0);
    /* Reopen the workspace for the lifecycle/telemetry loop. */
    HOST_CHECK(debug_render(&m,&e,1,1)==DEBUG_DRAW&&m.mode==PSU_DEBUG_MODE_WORKSPACE);
    HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
    for(int j=0;j<1000;j++){
        e.event=RENDER_BEGIN;e.result=-1;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.result=0;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.event=RENDER_PRESENT;e.scene_open=0;e.result=0;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.result=-1;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.event=RENDER_BEFORE_RESET;e.ready=0;HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_INVALIDATE);
        e.event=RENDER_RESET;e.result=-1;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.event=RENDER_BEFORE_END;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.event=RENDER_RESET;e.result=0;e.ready=1;e.generation++;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.event=RENDER_BEFORE_END;e.scene_open=0;HOST_CHECK(!debug_render(&m,&e,0,1));
        e.scene_open=1;HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_DRAW);
        t.event=TIMING_BEFORE_PACE;debug_timing(&m,&t);t.event=TIMING_AFTER_PACE;t.native_interval=100;t.selected_interval=25;t.frequency=6000;t.turbo_requested=1;debug_timing(&m,&t);
        i.event=INPUT_STATE;i.data=(void*)0x1234;i.size=272;i.result=0;debug_input(&m,&i);i.result=-1;debug_input(&m,&i);
    }
    HOST_CHECK(m.snapshot.scenes==1000&&m.snapshot.presents==2000&&m.snapshot.present_failures==1000);
    HOST_CHECK(m.snapshot.resets==2000&&m.snapshot.reset_failures==1000&&m.snapshot.generation==1001);
    HOST_CHECK(m.snapshot.pacing_calls==1000&&m.snapshot.native_interval==100&&m.snapshot.selected_interval==25&&m.snapshot.frequency==6000&&m.snapshot.turbo_requested);
    HOST_CHECK(m.snapshot.input_reads==2000&&m.snapshot.input_failures==1000);
    e.device=b;e.event=RENDER_BEFORE_END;HOST_CHECK(!debug_render(&m,&e,1,1));
    e.event=RENDER_CREATED;HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_SHUTDOWN&&m.device==b);
    e.event=RENDER_BEFORE_RELEASE;HOST_CHECK(debug_render(&m,&e,0,1)==DEBUG_SHUTDOWN&&!m.device);
    HOST_CHECK(!debug_render(&m,&e,0,1));
    puts("1000 debug lifecycle/telemetry cycles, F10/F11/Escape and Shift/Ctrl+F10 edges, focus-loss key suppression, wrapped history and discontinuities, 256 configuration dependency checks PASS");
}
'''
# Include real files so nested includes resolve exactly as in the production build.
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'test.c';c.write_text(head+'\n'+'\n'.join('#include "'+str(root/p)+'"' for p in ['core/config.inc','core/render_lifecycle.inc','core/timing.inc','core/input_lifecycle.inc','core/debug_monitor.inc'])+body)
    exe=Path(d)/'test';subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(c),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
# Test the actual one-shot diagnostics separately from Windows/render callbacks.
source=(root/'modules/debug_overlay.inc').read_text()
loggers=source[source.index('static void debug_log_once'):source.index('static void debug_timing_event')]
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'logs.c'
    p.write_text(head+r'''
static unsigned lines;
static char captured[160];
static char *put(char *p,const char *end,const char *s){while(p<end&&*s)*p++=*s++;return p;}
static void emit(const char* area, char *a, char*b, u32 n){HOST_CHECK(b-a<sizeof captured&&b-a<n);memcpy(captured,a,b-a);captured[b-a]=0;lines++;}
static u32 debug_last_result;
'''+loggers+r'''
int main(void){
    u32 seen=0;
    for(int i=0;i<1000;i++)for(int j=0;j<10;j++)debug_log_once(&seen,j,"test");
    HOST_CHECK(lines==10&&seen==1023);
    debug_log_once(&seen,32,"invalid");HOST_CHECK(lines==10);
    for(int i=0;i<1000;i++)for(int j=1;j<=10;j++)debug_log_result(j);
    HOST_CHECK(lines==20&&debug_last_result==2046);
    debug_log_result(0);debug_log_result(-1);debug_log_result(11);HOST_CHECK(lines==20);
    puts("20 unique diagnostics, repeated events suppressed PASS");
}
''')
    exe=Path(d)/'logs';subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
