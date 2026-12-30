"""Pinned auxiliary status ABI, actual owner/icon policies and focused patch transaction.
Run from any directory with --exe and optionally --online; --audit-dir exports all RTTI window families.
Host fixtures do not execute native game methods.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from collections import defaultdict

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'research/aoti-offline'))
from extract_rtti import PE, census

PROFILES = {
    'offline': ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', [
        ('TStatusDispPcard',0x8bec24,0x8bec1c,0x5bb0f0,0x5aeb70,0x5aeb80,0x5bb3f0,0x5e9310),
        ('TStatusDispShopSearch',0x8bf0cc,0x8bf0c0,0x5bb0f0,0x5aeb70,0x5aeb80,0x5bf1f0,0x5bf9b0),
        ('TStatusDispTerminal',0x8bf254,0x8bf248,0x5bb0f0,0x5aeb70,0x5aeb80,0x5c0130,0x5e9310),
        ('TWindowStatusItem',0x8baeac,0x8baea4,0x596c40,0x596940,0x596980,0x596c80,0x596cf0),
        ('TWindowStatusPlayer',0x8bb024,0x8bb01c,0x596830,0x596940,0x596980,0x598210,0x659230),
        ('TWindowStatusProduct',0x8bb194,0x8bb18c,0x599310,0x596940,0x596980,0x599410,0x59a150),
    ]),
    'online': ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', [
        ('TStatusDispPcard',0x8a79dc,0x8a79d4,0x5bbc20,0x5af6e0,0x5af6f0,0x5bbf20,0x424880),
        ('TStatusDispShopSearch',0x8a7e84,0x8a7e78,0x5bbc20,0x5af6e0,0x5af6f0,0x5bfeb0,0x5c0660),
        ('TStatusDispTerminal',0x8a800c,0x8a8000,0x5bbc20,0x5af6e0,0x5af6f0,0x5c0bf0,0x424880),
        ('TWindowStatusItem',0x8a3c64,0x8a3c5c,0x5976d0,0x597380,0x5973c0,0x597710,0x597780),
        ('TWindowStatusPlayer',0x8a3ddc,0x8a3dd4,0x597270,0x597380,0x5973c0,0x598ce0,0x501270),
        ('TWindowStatusProduct',0x8a3f4c,0x8a3f44,0x599de0,0x597380,0x5973c0,0x599ee0,0x59ac00),
    ]),
}

def verify(path, profile, audit_dir):
    pe = PE(path)
    digest, rows = PROFILES[profile]
    assert hashlib.sha256(pe.data).hexdigest() == digest
    tables = census(pe, code_end=pe.sections[0][0]+len(pe.sections[0][1]))
    by_va = {t['vtable']:t for t in tables}
    for name, vt, wrapper, *methods in rows:
        for va, offset in ((vt,0),(wrapper,0x88)):
            t=by_va[va]
            assert t['name']=='.?AV'+name+'@@' and t['subobject_offset']==offset, name
        offset=0x154 if name.startswith('TStatusDisp') else 0x148
        assert [pe.u32(vt+i) for i in (4,8,16,offset,offset+4)]==methods, name
    if profile=='offline':
        source=(ROOT/'profiles/aoti_offline_status_aux.h').read_text()
        guards=re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}',source)
        assert len(guards)==91 and sum(int(n) for _,n,_ in guards)==1766
        for va,n,raw in guards:
            b=bytes(int(x,16) for x in raw.split(','))
            assert len(b)==int(n) and pe.read(int(va,16),len(b))==b, va
    families=defaultdict(list)
    unresolved=[]
    for t in tables:
        if not t['subobject_offset'] and any(b['name']=='.?AVTWindowCore@@' for b in t['bases']):
            vt=t['vtable']; family=tuple(pe.u32(vt+i) for i in (4,8,16))
            if not all(pe.sections[0][0]<=x<pe.sections[0][0]+len(pe.sections[0][1]) for x in family):
                unresolved.append(t['name'][4:-2]);continue
            families[family].append(t['name'][4:-2])
    assert sum(map(len,families.values()))==115 and len(families)==89
    assert sorted(unresolved)==['TWindowAP','TWindowAPHelp','TWindowCP']
    if audit_dir:
        audit_dir.mkdir(parents=True,exist_ok=True)
        with (audit_dir/f'{profile}-ui-families.tsv').open('w',newline='') as f:
            w=csv.writer(f,delimiter='\t');w.writerow(['update','text','graphics','classes'])
            for k,names in sorted(families.items()):w.writerow([*(f'0x{x:08x}' for x in k),';'.join(sorted(names))])
    print(f'{profile}: six RTTI pairs, 30 method slots, 115 valid window candidates / 89 dispatch families; 3 unresolved candidates'+(', 91 spans / 1766 bytes' if profile=='offline' else ''))

def function(path,name):
    source=(ROOT/path).read_text()
    match=re.search(r'^static [^\n]*\b'+re.escape(name)+r'\(',source,re.M)
    assert match,name
    start=match.start(); i=source.index('{',match.end()); depth=1;j=i+1
    while depth:
        depth+=(source[j]=='{')-(source[j]=='}');j+=1
    return source[start:j]+'\n'

def host():
    geom=(ROOT/'modules/geometry_policy.inc').read_text()
    geometry=function('modules/geometry_policy.inc','menu_delta')+function('modules/geometry_policy.inc','bubble_delta')
    geometry+=geom[geom.index('/* One affine mapping'):geom.index('static int map_owner_icon')]
    owner=''.join(function('modules/owner_scope.inc',n) for n in ['owner_aux_status_transform','aux_status_panel_delta','detail_item_delta','begin_aux_status'])
    capture=function('modules/projects.inc','record_aux_status_project')
    src=(ROOT/'modules/icon_queue.inc').read_text(); sidecar=src[:src.index('#ifndef HOST_TEST')]+'#endif\n'
    plan=''.join(function('features/ui_install.inc',n) for n in ['verify_aux_status','stage_aux_status'])
    pre=r'''
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
#include <sys/mman.h>
typedef uint32_t u32;typedef uint8_t u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define ICON_QUEUE_SCOPE 1
#define HOST_TEST 1
#include "profiles/aoti_offline.h"
#include "profiles/aoti_offline_status_aux.h"
#include "core/ui_scale.h"
static u32 anchor_offset_known=1,anchor_offset_active=1;
typedef struct {u32 project,flags,logical,update_site,owner,vtable;} Project;
static Project q;
static Project *find_project(u32 k){return k==q.project?&q:0;}
static u32 *obj;
'''
    middle=r'''
static OwnerTransform owner_scope;
static int detail_item_graphics;
typedef struct {OwnerTransform t;u32 queue,buffer,start,epoch,status_variant;} IconBatch;
'''
    patches=r'''
static u32 failed_address,protects,flushes,fail_flush,fail_protect,protection[4096];
static int VirtualProtect(void *p,u32 n,u32 mode,u32 *old){u32 index=((uintptr_t)p-0x400000)>>12;HOST_CHECK(index<COUNT(protection));HOST_CHECK(((uintptr_t)p&4095)+n<=4096);*old=protection[index];if(++protects==fail_protect)return 0;protection[index]=mode;return 1;}
static void* GetCurrentProcess(void){return 0;}
static void OutputDebugStringA(const char *s){}
static int FlushInstructionCache(void *p,void *s,u32 n){return ++flushes!=fail_flush;}
#include "core/patch_journal.inc"
#include "core/patch_plan.inc"
static void hook_aux_detail_text(void){}static void hook_aux_detail_draw(void){}
'''
    checks=r'''
static unsigned cases,icons;
static u32 bits(float f){u32 v;memcpy(&v,&f,4);return v;}
static void reset(void){plan_reset();image_base=0x400000;image_size=0xab0000;protects=flushes=fail_flush=fail_protect=0;for(u32 i=0;i<COUNT(protection);i++)protection[i]=i&1?0x20:0x02;plan_feature=2;}
static const struct {u32 va,n;u8 bytes[32];} guards[]=PSU_AUX_STATUS_GUARDS;
static void unchanged(void){for(u32 i=0;i<COUNT(guards);i++)HOST_CHECK(!memcmp((void*)(uintptr_t)guards[i].va,guards[i].bytes,guards[i].n));}
int main(void){
 const u32 classes[]={PSU_AUX_PCARD_VTABLE,PSU_AUX_SHOP_VTABLE,PSU_AUX_TERMINAL_VTABLE,PSU_AUX_ITEM_VTABLE,PSU_AUX_PLAYER_VTABLE,PSU_AUX_PRODUCT_VTABLE};
 const u32 dims[][2]={{1366,768},{1920,1080},{2560,1440},{3840,2160},{7680,4320},{1920,1200},{3440,1440},{5120,1440},{2560,720},{1280,800},{1600,900}};
 obj=mmap((void*)0x490000,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(obj==(void*)0x490000);
 for(u32 c=0;c<COUNT(classes);c++)for(u32 d=0;d<COUNT(dims);d++)for(u32 p=50;p<=100;p++){
  u32 w=dims[d][0],h=dims[d][1],site=c<3?PSU_LIST_WINDOW_DRAW_SITE:PSU_VA_5969A5;float dx,dy;
  ui_scale_percent=p;memset(obj,0,0xb0);obj[0]=classes[c];obj[0x88/4]=PSU_AUX_STATUS_WRAPPER(obj[0]);obj[0x90/4]=1;obj[0xac/4]=1;
  q=(Project){1,0,0,PSU_AUX_STATUS_UPDATE(obj[0]),0,0};record_aux_status_project(&q,obj,1);HOST_CHECK(q.owner==(u32)(uintptr_t)obj);
  begin_aux_status(obj,w,h);HOST_CHECK(owner_scope.kind==30);HOST_CHECK(aux_status_panel_delta(&q,site,0,w,h,&dx,&dy)==30);HOST_CHECK(dx==owner_scope.dx&&dy==owner_scope.dy);
  HOST_CHECK(!aux_status_panel_delta(&q,site+1,0,w,h,&dx,&dy));HOST_CHECK(!aux_status_panel_delta(&q,site,1,w,h,&dx,&dy));
  for(u32 s=0;s<3;s++){u32 bars[]={PSU_VA_597F45,PSU_VA_597F57,PSU_VA_597F66};detail_item_graphics=0;HOST_CHECK(!detail_item_delta(bars[s],1,4,1,w,h,&dx,&dy));detail_item_graphics=c==3;HOST_CHECK((detail_item_delta(bars[s],1,4,1,w,h,&dx,&dy)==30)==(c==3));HOST_CHECK(!detail_item_delta(bars[s],1,3,1,w,h,&dx,&dy));HOST_CHECK(!detail_item_delta(bars[s],1,4,2,w,h,&dx,&dy));} detail_item_graphics=0;
  q.flags=1;begin_aux_status(obj,w,h);HOST_CHECK(!owner_scope.kind);q.flags=0;q.logical=1;HOST_CHECK(!aux_status_panel_delta(&q,site,0,w,h,&dx,&dy));q.logical=0;
  q.owner=0;obj[0xac/4]=2;record_aux_status_project(&q,obj,1);HOST_CHECK(!q.owner);obj[0xac/4]=1;obj[0x88/4]++;record_aux_status_project(&q,obj,1);HOST_CHECK(!q.owner);cases++;
 }
 ui_scale_percent=100;OwnerTransform t;HOST_CHECK(safe_area_transform(&t,30,3840,2160,1));
 static u32 records[255][12],saved[12],out[12];IconBatch b;
 for(u32 variant=3;variant<=4;variant++)for(u32 id=0;id<=2002;id++){
  u32 *r=records[1]; memset(r,0,48);r[0]=id;r[1]=0xff00ffff;r[2]=bits(400);r[3]=bits(300);r[4]=r[5]=bits(1);r[8]=r[9]=bits(9999);r[10]=bits(-10);memcpy(saved,r,48);
  clear_icon_tags();begin_icon_batch(&b,1,2,1,&t,3840,2160);b.status_variant=variant;
  int yes=variant==3?product_status_icon_id(id):id==89;HOST_CHECK(end_icon_batch(&b,1,2,2,&records[0][0],3840,2160)==(u32)yes);HOST_CHECK(consume_icon(1,2,2,1,r,out,3840,2160)==yes);HOST_CHECK(take_low_icon_owned()==yes);HOST_CHECK(!memcmp(r,saved,48));
  if(yes){HOST_CHECK(!memcmp(out+6,r+6,16));HOST_CHECK(out[0]==id&&out[1]==r[1]&&out[10]==r[10]);}HOST_CHECK(!consume_icon(1,2,2,1,r,out,3840,2160));icons++;
 }
 /* Independent positive cases from native table and immediate returns. */
 const u32 expected[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,30,89,98,99,100,101,102,103,104,108,109,110,178,179,180,181,182,183,184,186,187,188,189,190,191,192,193,194,196,197,201,202,204,205,206,207,210,211,289,290,291,292,293,294,295,296,297,298,299,300,303,304,305,306,340,370,371,372,376};
 for(u32 id=0;id<=2002;id++){int yes=0;for(u32 i=0;i<COUNT(expected);i++)yes|=id==expected[i];HOST_CHECK(product_status_icon_id(id)==yes);}
 printf("%u owner/resolution/scale cases; %u icon ID/variant cases PASS\n",cases,icons);
 void *m=mmap((void*)0x500000,0x400000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(m==(void*)0x500000);
 for(u32 i=0;i<COUNT(guards);i++)memcpy((void*)(uintptr_t)guards[i].va,guards[i].bytes,guards[i].n);
 reset();HOST_CHECK(verify_aux_status()&&stage_aux_status()&&plan_count==5&&verified_count==96);
 unsigned mutations=0;
 for(u32 i=0;i<COUNT(guards);i++)for(u32 j=0;j<guards[i].n;j++){
   u8 *p=(u8*)(uintptr_t)(guards[i].va+j);reset();*p^=1;HOST_CHECK(!verify_aux_status()&&!protects);*p^=1;unchanged();
   reset();HOST_CHECK(verify_aux_status()&&stage_aux_status());*p^=1;HOST_CHECK(commit_plan()==-1&&!protects);*p^=1;unchanged();mutations++;
 }
 for(u32 i=1;i<=5;i++)for(u32 mode=0;mode<3;mode++){
   reset();HOST_CHECK(verify_aux_status()&&stage_aux_status());if(mode==0)fail_protect=2*i-1;else if(mode==1)fail_flush=i;else fail_protect=2*i;
   HOST_CHECK(commit_plan()==-2&&!journal_count);unchanged();for(u32 j=0;j<COUNT(protection);j++)HOST_CHECK(protection[j]==(j&1?0x20:0x02));
 }
 reset();for(u32 i=0;i<1955;i++)HOST_CHECK(match(guards[0].va,guards[0].bytes,guards[0].n));HOST_CHECK(verify_aux_status()&&stage_aux_status());HOST_CHECK(verified_count==2051&&plan_count==5);HOST_CHECK(commit_plan()==1);
 printf("%u preflight + late guard mutations; 15 rollback faults; 2051-span capacity PASS\n",mutations);
 return 0;
}
'''
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp); c=p/'test.c'; c.write_text(pre+geometry+middle+capture+owner+sidecar+patches+plan+checks)
        for flags in (['cc','-O2'],['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']):
            exe=p/'test';subprocess.run(flags+['-fPIE','-pie','-I',str(ROOT),str(c),'-lm','-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--online',type=Path);parser.add_argument('--audit-dir',type=Path)
    args=parser.parse_args();verify(args.exe,'offline',args.audit_dir)
    if args.online:verify(args.online,'online',args.audit_dir)
    host()
