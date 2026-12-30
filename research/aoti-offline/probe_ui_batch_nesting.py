#!/usr/bin/env python3
"""Characterize existing low-atlas nested-range behavior; not a runtime acceptance test."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools'))
from source_slice import declaration_range

source = (ROOT/'modules/geometry_policy.inc').read_text()
geometry = source[source.index('static int bubble_delta'):source.index('static int bubble_site')]
geometry += declaration_range(source, 'typedef struct {u32 kind,w,h;float dx,dy;} OwnerTransform;',
                              'static int safe_area_transform')
geometry += source[source.index('static int map_icon_record'):source.index('static u32 map_large_icon_records')]
source = (ROOT/'modules/icon_queue.inc').read_text()
sidecar = source[:source.index('#ifndef HOST_TEST')]+'#endif\n'
fixture = r'''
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
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define ICON_QUEUE_SCOPE 1
#include "core/ui_scale.h"
#include "geometry.inc"
typedef struct { OwnerTransform t; u32 queue, buffer, start, epoch, status_variant; } IconBatch;
#include "sidecar.inc"
static u32 records[255][12];
int main(void) {
    OwnerTransform outer, inner;
    IconBatch a, b;
    ui_scale_percent=75;
    HOST_CHECK(make_owner_transform(&outer,30,3840,2160,100,200));
    HOST_CHECK(make_owner_transform(&inner,30,3840,2160,300,400));
    for (u32 same_domain=0; same_domain<2; ++same_domain) {
        clear_icon_tags(); memset(records,0,sizeof(records));
        records[1][0]=89; records[2][0]=same_domain?89:52;
        begin_icon_batch(&a,1,2,1,&outer,3840,2160);
        begin_icon_batch(&b,1,2,2,&inner,3840,2160);
        b.status_variant=same_domain?0:1;
        HOST_CHECK(end_icon_batch(&b,1,2,3,&records[0][0],3840,2160)==1);
        HOST_CHECK(icon_tags[2].t.kind==30 && icon_tags[2].t.dx==inner.dx);
        end_icon_batch(&a,1,2,3,&records[0][0],3840,2160);
        HOST_CHECK(icon_tags[1].t.kind==30 && icon_tags[1].t.dx==outer.dx);
        if (!same_domain) {
            printf("different domain: child tag %s\n",icon_tags[2].t.kind?"survives":"lost");
        } else {
            printf("same domain: child transform %s\n",icon_tags[2].t.kind && icon_tags[2].t.dx==inner.dx?"survives":"overwritten or lost");
        }
    }
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'geometry.inc').write_text(geometry)
    (p/'sidecar.inc').write_text(sidecar)
    (p/'probe.c').write_text(fixture)
    for flags in (['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']):
        print(flags[0], flush=True)
        subprocess.run(flags+['-I',str(ROOT),'-I',str(p),str(p/'probe.c'),'-lm','-o',str(p/'probe')],check=True)
        subprocess.run([str(p/'probe')],check=True)
