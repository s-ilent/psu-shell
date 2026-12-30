#!/usr/bin/env python3
"""Pure policy/queue tests; optional AOTI offline signature and patch-span check.
Run from repository root. Does not execute game code."""
from _repo import ROOT as _REPO_ROOT
import csv, hashlib, pathlib, struct, subprocess, sys, tempfile
from profile_reader import literal_defines
root=_REPO_ROOT
source=r'''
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
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32; typedef uint8_t u8;
#include "modules/highfps/font_replay.h"
#include "modules/highfps/lod_replay.h"
#include "modules/highfps/camera_predict.h"
#include "modules/highfps/schedule.h"
#include "modules/highfps/lod_pose.h"
#include "modules/highfps/model_pose.h"
#include "modules/highfps/native_motion.h"
static BModelHistory mh[B_MODEL_SLOTS];
static BFontSnapshot fs;
static u32 f[23],pool[B_GLYPH_CAP*B_GLYPH_WORDS];
static BLodSnapshot ls;
static BLodView views[B_LOD_N];
static unsigned short count[B_LOD_N];
static u8 bytes[B_LOD_N][B_LOD_STRIDE*2];
static void font_init(u32 n){
    memset(f,0,sizeof f);memset(pool,0,sizeof pool);
    f[16]=120000;f[18]=0x10000;f[19]=120000-n*60;f[20]=60;f[21]=f[18]+n*60;f[22]=n;
    if(n==2){f[8]=f[18];f[12]=f[18]+60;pool[4]=f[12];}
}
static void font_flush(void){memset(f+8,0,8*sizeof(u32));f[19]=120000;f[21]=f[18];f[22]=0;}
static void lod_init(void){
    memset(&ls,0,sizeof ls);memset(bytes,0,sizeof bytes);
    for(u32 i=0;i<B_LOD_N;i++){count[i]=1;views[i]=(BLodView){i+1,i+100,2,1,bytes[i],count+i};bytes[i][0]=12;bytes[i][0x22]=7;bytes[i][0x42]=1;}
}
static void lod_consume(void){for(u32 i=0;i<B_LOD_N;i++){views[i].count=count[i]=0;bytes[i][0x22]=8;bytes[i][0x42]=0;}}
int main(void){
    u32 i,rate,slot,freqs[]={10000000u,3579545u,4294967295u};
    for(rate=60;rate<=240;rate+=60)for(i=0;i<3;i++)for(slot=1;slot<=b_rate_slots(rate);slot++){
        HOST_CHECK(b_rate_offset(freqs[i],rate,slot)==(uint64_t)freqs[i]*slot/rate);
        HOST_CHECK(b_rate_offset(freqs[i],rate,slot)+b_rate_late(freqs[i],rate)<freqs[i]/60);
        HOST_CHECK(fabs(b_rate_fraction(rate,slot)-(double)slot*60/rate)<1e-12);
    }
    HOST_CHECK(!b_rate_slots(144)&&!b_rate_offset(10000000,144,1)&&!b_rate_late(0,0));
    for(i=0;i<32;i++)HOST_CHECK(b_shared_eligible(60,i&1,i&2,i&4,i&8,i&16)==(i==7));
    HOST_CHECK(!b_shared_eligible(30,1,1,1,0,0));
    font_init(2);HOST_CHECK(b_font_save(&fs,1,f,pool));
    for(i=0;i<3;i++){font_flush();HOST_CHECK(b_font_restore(&fs,1,f,pool)==1&&f[22]==2);}
    font_flush();HOST_CHECK(b_font_restore(&fs,2,f,pool)==3&&!f[22]);
    pool[0]=9;HOST_CHECK(b_font_restore(&fs,1,f,pool)==4&&!f[22]);pool[0]=0;
    f[8]=f[18];HOST_CHECK(b_font_restore(&fs,1,f,pool)==3);
    font_init(2);pool[19]=f[18];HOST_CHECK(!b_font_save(&fs,1,f,pool));
    font_init(2);pool[4]=f[18]+120;HOST_CHECK(!b_font_save(&fs,1,f,pool));
    font_init(0);HOST_CHECK(b_font_save(&fs,1,f,pool)&&b_font_restore(&fs,1,f,pool)==1);
    lod_init();HOST_CHECK(b_lod_save(&ls,99,views));lod_consume();HOST_CHECK(b_lod_seal(&ls,99,views));
    for(i=0;i<3;i++){
        HOST_CHECK(b_lod_rearm(&ls,99,views)&&b_lod_restore(&ls,99,views));
        for(u32 j=0;j<B_LOD_N;j++)HOST_CHECK(count[j]==1&&bytes[j][0x22]==7);
        lod_consume();HOST_CHECK(b_lod_finish(&ls,99,views));
        for(u32 j=0;j<B_LOD_N;j++)HOST_CHECK(!count[j]&&bytes[j][0x22]==8&&!bytes[j][0x42]);
    }
    bytes[0][0]=15;HOST_CHECK(!b_lod_rearm(&ls,99,views));
    lod_init();views[0].count=3;HOST_CHECK(!b_lod_save(&ls,99,views));
    lod_init();HOST_CHECK(b_lod_save(&ls,99,views));lod_consume();bytes[0][0]=13;HOST_CHECK(!b_lod_seal(&ls,99,views));
    lod_init();HOST_CHECK(b_lod_save(&ls,99,views));lod_consume();HOST_CHECK(b_lod_seal(&ls,99,views));HOST_CHECK(!b_lod_restore(&ls,98,views));views[0].base++;HOST_CHECK(!b_lod_restore(&ls,99,views));
    float a[16]={0},b[16]={0},m[16],inv[16],dir[6];a[0]=a[5]=a[10]=a[15]=b[0]=b[5]=b[10]=b[15]=1;b[12]=3;
    HOST_CHECK(bca_predict(a,b,m,inv,dir)&&bca_consistent(m,inv,dir)&&fabs(m[12]-4.5)<1e-5);
    b[12]=100;HOST_CHECK(!bca_predict(a,b,m,inv,dir));b[12]=0;b[0]=NAN;HOST_CHECK(!bca_predict(a,b,m,inv,dir));
    memset(a,0,sizeof a);memset(b,0,sizeof b);a[0]=a[5]=a[10]=a[15]=b[0]=b[5]=b[10]=b[15]=1;b[12]=6;
    for(rate=120;rate<=240;rate+=60)for(slot=1;slot<=b_rate_slots(rate);slot++){
        double phase=b_rate_fraction(rate,slot);HOST_CHECK(b_pose_palette_at(a,b,m,1,phase));HOST_CHECK(fabs(m[12]-6*phase)<1e-5&&a[12]==0&&b[12]==6);
    }
    b[0]=2;HOST_CHECK(!b_pose_palette_at(a,b,m,1,.5));b[0]=NAN;HOST_CHECK(!b_pose_palette_at(a,b,m,1,.5));
    HOST_CHECK(b_pose_next(9,10)==0&&b_pose_next(1,10)==2&&b_pose_next(-1,10)==-1&&b_pose_next(10,10)==-1&&b_pose_next(0,1)==-1);
    {BModelKey key={1,2,3,4,5,6,1},other=key;float *pred;
    memset(a,0,sizeof a);memset(b,0,sizeof b);a[0]=a[5]=a[10]=a[15]=b[0]=b[5]=b[10]=b[15]=1;b[12]=3;
    HOST_CHECK(bm_observe(mh,&key,1,a)&&!bm_replay(mh,&key,1,a));HOST_CHECK(bm_observe(mh,&key,2,b));
    for(rate=120;rate<=240;rate+=60)for(slot=1;slot<=b_rate_slots(rate);slot++){
        double phase=b_rate_fraction(rate,slot);pred=bm_replay_at(mh,&key,2,b,phase);HOST_CHECK(pred&&fabs(pred[12]-3*(1+phase))<1e-5&&b[12]==3);
    }
    other.root=7;HOST_CHECK(!bm_replay(mh,&other,2,b));b[12]=4;HOST_CHECK(!bm_observe(mh,&key,2,b)&&!bm_replay(mh,&key,2,b));
    HOST_CHECK(bm_observe(mh,&key,3,b)&&!bm_replay(mh,&key,3,b));bm_clear(mh);HOST_CHECK(!bm_replay(mh,&key,3,b));}
    {u32 a[24]={0},b[24]={0},actual[24]={0},merged[24],changed,p,r,d;float next;
    HOST_CHECK(bn_time(1.5f,0,10,&next)&&next==1.75f&&!bn_time(9.75f,0,10,&next));
    HOST_CHECK(bn_track_safe(0x100)&&!bn_track_safe(0x40000)&&!bn_track_safe(0x80000));
    HOST_CHECK(bn_node_safe(0,-1,0)&&!bn_node_safe(0,1,1)&&!bn_node_safe(0x8000,0,1));
    b[3]=0x7fc00000;b[0]=0x3f800000;b[4]=0x3f800000;actual[1]=0x40000000;
    HOST_CHECK(bn_diff(a,b,2,&changed)&&changed==2);
    HOST_CHECK(bn_merge(a,b,actual,merged,2,&p,&r,&d)&&p==1&&r==1&&d==1&&merged[1]==actual[1]&&merged[4]==b[4]);
    b[8]=0x7fc00000;HOST_CHECK(!bn_merge(a,b,actual,merged,2,&p,&r,&d));}
    puts("HighFPS queue/slot/camera/LOD, NN model prediction and native pose guards PASS");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d);(p/'test.c').write_text(source)
    subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-I',str(root),str(p/'test.c'),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
profile=(root/'profiles/aoti_offline.h').read_text()
defs={name[6:]: value for name, value in literal_defines(profile).items() if name.startswith('PSU_B_')}
def addr(key):return int(defs[key],0)
def sig(key):return bytes(int(x,0) for x in defs[key+'_SIG'].strip('{}').split(','))
calls=['FRAME','CAMERA','DRAW_A','DRAW_B','BEGIN','TARGETS','POST','PRESENT','PACE','RESET']
checks=[(addr(k+'_SITE'),b'\xe8'+struct.pack('<i',addr(k)-addr(k+'_SITE')-5)) for k in calls]
checks += [(addr('FONT_SITE'),b'\xe9'+struct.pack('<i',addr('FONT')-addr('FONT_SITE')-5))]
checks += [(addr(k+'_SITE'),sig(k)) for k in ('GROUP','LOCK')]
checks += [(addr(k),sig(k)) for k in ('RESET','LOD_PRODUCE','LOD_CONSUME','LOD_ADVANCE','LOD_HIDE','LOD_SHOW')]
checks += [(addr(k+'_SITE'),b'\xe8'+struct.pack('<i',addr('LOD_PALETTE')-addr(k+'_SITE')-5)) for k in ('LOD_PALETTE_A','LOD_PALETTE_B')]
checks += [(addr(k),sig(k)) for k in ('LOD_PALETTE','LOD_PALETTE_BODY')]
checks += [(addr(k),sig(k)) for k in ('FRAME','PACE','CAMERA','DRAW_A','DRAW_B','FONT','BEGIN','TARGETS','POST','PRESENT')]
checks += [(addr(k+'_SITE'),b'\xe8'+struct.pack('<i',addr(k)-addr(k+'_SITE')-5)) for k in ('MODEL_PALETTE_A','MODEL_PALETTE_B','MODEL_RIGID_A','MODEL_RIGID_B')]
checks += [(addr(k),sig(k)) for k in ('MODEL_PALETTE_A','MODEL_PALETTE_B','MODEL_RIGID_A','MODEL_RIGID_B','MODEL_COUNT','MODEL_INDEX','MODEL_STRIDE','MODEL_RIGID_OFFSET')]
motion_calls=[('MOTION_EVAL_SITE','MOTION_EVAL'),('MOTION_WORK_SITE','MOTION_WORK'),('MOTION_NODE_A_SITE','MOTION_NODE'),('MOTION_NODE_B_SITE','MOTION_NODE'),('MOTION_NODE_C_SITE','MOTION_NODE'),('MOTION_NODE_D_SITE','MOTION_NODE'),('MOTION_BUILD_SITE','MOTION_BUILD'),('MOTION_ALT_SITE','MOTION_ALT'),('MOTION_PALETTE_A_SITE','MOTION_PALETTE'),('MOTION_PALETTE_B_SITE','MOTION_PALETTE')]
checks += [(addr(k),b'\xe8'+struct.pack('<i',addr(v)-addr(k)-5)) for k,v in motion_calls]
checks += [(addr(k),sig(k)) for k in ('MOTION_EVAL','MOTION_WORK','MOTION_NODE','MOTION_BUILD','MOTION_ALT','MOTION_PALETTE','MOTION_CALLBACK','MOTION_TIME')]
checks += [(addr('LOD_ACTOR_SITE'),b'\xe8'+struct.pack('<i',addr('LOD_ACTOR_PRODUCER')-addr('LOD_ACTOR_SITE')-5))]
checks += [(addr(k),sig(k)) for k in ('LOD_ACTOR_PRODUCER','LOD_ACTOR_ARGS_A','LOD_ACTOR_ARGS_B','LOD_ACTOR_POSITION','LOD_ACTOR_RET','LOD_ACTOR_COPY_A','LOD_ACTOR_COPY_B','LOD_ACTOR_COPY_C','LOD_WORLD_TRANS_A','LOD_WORLD_TRANS_B','LOD_WORLD_MULT')]
checks += [(addr('MATERIAL_SITE'),b'\xe8'+struct.pack('<i',addr('MATERIAL_TEXTURE')-addr('MATERIAL_SITE')-5))]
checks += [(addr(k),sig(k)) for k in ('MATERIAL_TEXTURE','MATERIAL_ARGS','MATERIAL_UV','MATERIAL_STAGE','MATERIAL_CONTEXT','MATERIAL_MODE')]
particle_sites=['PARTICLE_A_SITE','PARTICLE_B_SITE','PARTICLE_C_SITE','PARTICLE_D_SITE','PARTICLE_E_SITE','PARTICLE_F_SITE']
checks += [(addr(k),b'\xe8'+struct.pack('<i',addr('PARTICLE_DRAW')-addr(k)-5)) for k in particle_sites]
checks += [(addr(k),sig(k)) for k in ('PARTICLE_DRAW','PARTICLE_GATE','PARTICLE_RETURN','PARTICLE_A_ARGS','PARTICLE_B_ARGS','PARTICLE_C_ARGS','PARTICLE_D_ARGS','PARTICLE_E_ARGS','PARTICLE_F_ARGS')]
checks += [(addr('PARTICLE_VERTEX_SITE'),b'\xe8'+struct.pack('<i',addr('PARTICLE_VERTEX_SUBMIT')-addr('PARTICLE_VERTEX_SITE')-5))]
checks += [(addr(k),sig(k)) for k in ('PARTICLE_VERTEX_SUBMIT','PARTICLE_VERTEX_ARGS','PARTICLE_VERTEX_MODE_A','PARTICLE_VERTEX_COPY_A','PARTICLE_VERTEX_MODE_B','PARTICLE_VERTEX_COPY_B','PARTICLE_VERTEX_TABLE_A','PARTICLE_VERTEX_TABLE_B','PARTICLE_CLOCK_ADVANCE','PARTICLE_CALLBACK','PARTICLE_VERTEX_MODE_SET','PARTICLE_VERTEX_STATE')]
checks += [(addr(k),sig(k)) for k in ('PARTICLE_VERTEX_TABLE_C','PARTICLE_VERTEX_TABLE_D','PARTICLE_VERTEX_FORMAT_C','PARTICLE_VERTEX_COPY_C','PARTICLE_VERTEX_UV_C','PARTICLE_VERTEX_FORMAT_D','PARTICLE_VERTEX_COPY_D','PARTICLE_VERTEX_UV_D','PARTICLE_VERTEX_STATE_D')]
checks += [(addr('PARTICLE_UPDATE_SITE'),b'\xe8'+struct.pack('<i',addr('PARTICLE_UPDATE')-addr('PARTICLE_UPDATE_SITE')-5))]
checks += [(addr(k),sig(k)) for k in ('PARTICLE_UPDATE','PARTICLE_UPDATE_ARGS','PARTICLE_UPDATE_RESET')]
checks += [(addr('MATERIAL_EVAL_SITE'),b'\xe8'+struct.pack('<i',addr('MATERIAL_EVAL')-addr('MATERIAL_EVAL_SITE')-5))]
checks += [(addr(k),sig(k)) for k in ('MATERIAL_EVAL_ARGS','MATERIAL_EVAL','MATERIAL_COPY','MATERIAL_COPY_PAYLOAD','MATERIAL_TRACKS','MATERIAL_TRACK_DISPATCH','MATERIAL_TRACK_FIND','MATERIAL_UV_TRACK','MATERIAL_UV_PAIR','MATERIAL_UV_SCALAR','MATERIAL_SCALAR_LINEAR','MATERIAL_PAIR_LINEAR','MATERIAL_TIME_MAP')]
checks += [(addr(k),sig(k)) for k in ('MATERIAL_STEP_SCALAR','MATERIAL_STEP_PAIR','MATERIAL_HERMITE_SCALAR','MATERIAL_UV_SCALAR_TABLE','MATERIAL_COLOR_RGB','MATERIAL_COLOR_ALPHA','MATERIAL_HERMITE_CONSTANT')]
checks += [(addr(k),sig(k)) for k in ('MATERIAL_BEZIER_SCALAR','MATERIAL_BEZIER_VALUE','MATERIAL_BEZIER_SOLVER','MATERIAL_BEZIER_NEWTON','MATERIAL_BEZIER_STOP','MATERIAL_BEZIER_DISPATCH','MATERIAL_BEZIER_CONST','MATERIAL_BEZIER_EPS','MATERIAL_BEZIER_DELTA')]
checks += [(addr(k),sig(k)) for k in ('ORD_DRAW_PAIR','ORD_TICK_ADVANCE','ORD_FRAME_MAINT')]
checks += [(addr(k),sig(k)) for k in ('CAM_VIEW_SET','CAM_PROJ_SET','CAM_LIGHT_REFRESH','CAM_LIGHT_TAIL','CAM_LIGHT_LOOP','CAM_DIRTY','CAM_GROUP4','CAM_DRAW_RETURN','CAM_COPY','CAM_DEVICE')]
checks += [(addr(k),sig(k)) for k in ('CSD_EVAL_ARGS','CSD_EVAL','CSD_CLOCK','CSD_CLOCK_JOIN','CSD_DRAW_ARGS','CSD_DRAW','CSD_CHANNEL_ARGS','CSD_CHANNEL','CSD_SCENE_VTABLE','CSD_DELTA','CSD_EVAL_RET','CSD_CHANNEL_RET')]
checks += [(addr(k+'_SITE'),b'\xe8'+struct.pack('<i',addr(k)-addr(k+'_SITE')-5)) for k in ('CSD_EVAL','CSD_DRAW','CSD_CHANNEL')]
checks += [(addr(k),sig(k)) for k in ('CSD_CAST_ARGS','CSD_CAST','CSD_CAST_DERIVE','CSD_CAST_FLAGS','CSD_CAST_OVERRIDE','CSD_CAST_MASK','CSD_PARENT','CSD_CURRENT','CSD_SELF_PARENT','CSD_GROUP','CSD_GROUP_CAST','CSD_GROUP_LIST','CSD_CAST_MOTION','CSD_CAST_NO_MOTION','CSD_CANVAS_DIM','CSD_CANVAS_ASPECT','CSD_CANVAS_ORIGIN')]
checks += [(addr('CSD_CAST_SITE'),b'\xe8'+struct.pack('<i',addr('CSD_CAST')-addr('CSD_CAST_SITE')-5))]
checks += [(addr(k),sig(k)) for k in ('CSD_SUBMIT_TEXTURED','CSD_SUBMIT_PLAIN','CSD_SUBMIT_MULTI','CSD_SUBMIT_COMPACT','CSD_RENDERER_INIT','CSD_RENDERER_SLOT_A','CSD_RENDERER_SLOT_B','CSD_RENDERER_GET','CSD_RENDERER_SUBMIT','CSD_RENDERER_SUBMIT_TAIL','CSD_RENDERER_FORMAT','CSD_COPY_COMPACT','CSD_COPY_EXTENDED','CSD_LOCKED_COMPACT','CSD_LOCKED_EXTENDED','CSD_SUBMIT_UP','CSD_SUBMIT_VB','CSD_COMPACT_SOURCE','CSD_TEXTURED_SOURCE','CSD_PLAIN_SOURCE','CSD_MULTI_SOURCE')]
checks += [(addr(k),sig(k)) for k in ('CSD_ANCHOR_WRAPPER','CSD_ANCHOR_RETURN','CSD_ANCHOR_INNER','CSD_ANCHOR_RATIO','CSD_ANCHOR_OUTPUT','CSD_ANCHOR_TINT_PTR','CSD_ANCHOR_AFFINE','CSD_ANCHOR_ORIGIN','CSD_ANCHOR_CACHED_STATUS','CSD_ANCHOR_CACHED_RANK','CSD_ANCHOR_TEXT','CSD_ANCHOR_ICON','CSD_ANCHOR_MIXED','CSD_ANCHOR_CACHE_596','CSD_ANCHOR_CACHE_5AE','CSD_ANCHOR_CACHE_5AEB','CSD_ANCHOR_CACHE_5B6','CSD_ANCHOR_CACHE_5BB1','CSD_ANCHOR_CACHE_5BBC','CSD_ANCHOR_CACHE_5BE','CSD_ANCHOR_CACHE_69C')]
checks += [(addr('CSD_ANCHOR_SITE'),b'\xe8'+struct.pack('<i',addr('CSD_ANCHOR_INNER')-addr('CSD_ANCHOR_SITE')-5))]
claims=[(addr(k+'_SITE'),5) for k in ('FRAME','CAMERA','DRAW_A','DRAW_B','FONT','GROUP','LOCK','PACE','LOD_PALETTE_A','LOD_PALETTE_B','MODEL_PALETTE_A','MODEL_PALETTE_B','MODEL_RIGID_A','MODEL_RIGID_B')]
claims += [(addr(k),5) for k,v in motion_calls]
claims.append((addr('LOD_ACTOR_SITE'),5))
claims.append((addr('MATERIAL_SITE'),5))
claims += [(addr(k),5) for k in particle_sites]
claims.append((addr('PARTICLE_VERTEX_SITE'),5))
claims.append((addr('PARTICLE_UPDATE_SITE'),5))
claims.append((addr('MATERIAL_EVAL_SITE'),5))
claims += [(addr('CAM_VIEW_SET'),5),(addr('CAM_PROJ_SET'),5)]
claims += [(addr(k+'_SITE'),5) for k in ('CSD_EVAL','CSD_DRAW','CSD_CHANNEL')]+[(addr('CSD_CLOCK_JOIN'),6)]
claims += [(addr('CSD_CAST_SITE'),5)]
claims += [(addr(k),6) for k in ('CSD_SUBMIT_TEXTURED','CSD_SUBMIT_PLAIN','CSD_SUBMIT_MULTI','CSD_SUBMIT_COMPACT')]
claims += [(addr('CSD_ANCHOR_SITE'),5)]
with (root/'evidence/patch-claims-aoti-offline-all.csv').open() as f:
    other=list(csv.DictReader(f))
for row in other:
    start=int(row['va'],0);end=start+int(row['length'])
    for a,b in checks:
        assert not (a<end and start<a+len(b)),('write/read overlap',row,hex(a))
    for a,n in claims:
        assert not (a<end and start<a+n),('write/write overlap',row,hex(a))
print(f'{len(claims)} proposed HighFPS writes and {len(checks)} verification spans vs {len(other)} existing writes: PASS')
if len(sys.argv)>1:
    for name in sys.argv[1:]:
        from inspect_build import PE
        image=PE(name)
        for a,b in checks:
            assert image.read(a,len(b))==b,(name,hex(a))
    print(f'{len(checks)} signature checks x {len(sys.argv)-1} supplied PE(s) PASS')
