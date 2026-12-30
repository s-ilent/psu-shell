"""Validate real graphics staging against the original PE. Uses the shared
patch-plan implementation; the fake hook destinations are never executed.
Usage: python graphics/test_graphics_sites.py <PsuIlluminusOff.exe>
"""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[1] / 'tools'))
from pathlib import Path
import csv,re,subprocess,sys,tempfile
from inspect_build import PE
root=Path(__file__).resolve().parent; repo=root.parent
sys.path.insert(0, str(repo))
from profile_reader import macro_rows, signature_spans
pe=PE(sys.argv[1]); assert pe.base==0x400000
profile=(root/'profiles/scene_precision_profile.inc').read_text()
site_lines=(root/'profiles/aoti_graphics_sites.inc').read_text()
rows=[]
for a, fn, sig in macro_rows(site_lines, 'GD_SITE', ('address', 'identifier')):
    assert len(sig)==18 and pe.read(a-12,18)==sig,(hex(a),fn);rows.append((a,fn,sig))
assert len(rows)==93
spans=[]
for a, sig in signature_spans(profile, 'PSU_SCENE_', 13):
    assert pe.read(a,len(sig))==sig,hex(a);spans.append((a,sig))
for a,sig in [(0x4774e7,'e8e43f0200'),(0x47755d,'e86e3f0200'),(0x553ce5,'50eb026a00ff561083c4048b760885f675d1')]:assert pe.read(a,len(bytes.fromhex(sig)))==bytes.fromhex(sig);spans.append((a,bytes.fromhex(sig)))
upload_rows=[]
for a, n, sig in macro_rows((root/'profiles/aoti_readable_buffers.inc').read_text(), 'GP_READABLE', ('address', 'decimal')):
    assert len(sig)==n and pe.read(a,len(sig))==sig;assert sig[:1]==b'\x68' and sig[1] in (8,24) and sig[2:5]==b'\x02\0\0';upload_rows.append((a,sig))
assert len(upload_rows)==18
mirror_rows=[]
for a, fn, n, sig in macro_rows((root/'profiles/aoti_upload_mirror.inc').read_text(), 'GU_SITE', ('address', 'identifier', 'decimal')):
    assert len(sig)==n and pe.read(a,len(sig))==sig,(hex(a),fn);mirror_rows.append((a,fn,sig))
assert len(mirror_rows)==24
font_rows=[]
for a, fn, b, n, sig in macro_rows((root/'profiles/aoti_font_sdf.inc').read_text(), 'FS_SITE', ('address', 'identifier', 'decimal', 'decimal')):
    assert len(sig)==b+n and pe.read(a-b,b+n)==sig,(hex(a),fn);font_rows.append((a,fn,sig))
assert len(font_rows)==5
material_rows=[]
for a,fn,t in re.findall(r'MT_SITE\((0x[0-9a-f]+)u,(\w+),(0x[0-9a-f]+)u\)',(root/'profiles/aoti_material_probe.inc').read_text()):
    a,t=int(a,16),int(t,16);sig=b'\xe8'+(t-a-5).to_bytes(4,'little',signed=True)
    assert pe.read(a,5)==sig,(hex(a),fn);material_rows.append((a,fn,sig))
assert len(material_rows)==37
for a,fn,hexstr in [(0x5cc734,'hook_mt_lock','6a0050ff514c'),(0x5cc783,'hook_mt_unlock','6a0053ff5150'),(0x5cc76f,'hook_mt_upload_copy','f3a58bc883e103f3a4')]:
    sig=bytes.fromhex(hexstr);assert pe.read(a,len(sig))==sig;material_rows.append((a,fn,sig))
claims=list(csv.DictReader((repo/'evidence/patch-claims-graphics-port.csv').open()));assert len(claims)==143
for r in claims:
    a=int(r['va'],16);n=int(r['length']);assert pe.read(a,n)==bytes.fromhex(r['original_hex'])
assert all(a+n<=b or b+m<=a for i,r in enumerate(claims) for q in claims[i+1:] for a,n,b,m in [(int(r['va'],16),int(r['length']),int(q['va'],16),int(q['length']))])
for a,_,sig in material_rows:
    assert all(a+len(sig)<=int(r['va'],16) or int(r['va'],16)+int(r['length'])<=a for r in claims)
assert all(a+len(sig)<=b or b+len(other)<=a for i,(a,_,sig) in enumerate(material_rows) for b,_,other in material_rows[i+1:])
print(f'{len(material_rows)} material probe signatures and disjoint historical claims PASS')
print(f'{len(rows)} detail signatures, {len(spans)} precision/scene-end/dispatcher spans, {len(upload_rows)} diagnostic allocation guards, {len(mirror_rows)} upload mirror spans, {len(font_rows)} font lock/unlock spans, {len(claims)} unique write claims PASS')
# actual shared patch plan, with an in-memory write sink only
head=r'''
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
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
#include <stdlib.h>
#include <sys/mman.h>
typedef uint32_t u32;typedef uint8_t u8;
#define COUNT(x) (sizeof(x)/sizeof(*(x)))
#define FEATURE_UI 1
#define FEATURE_SCENE_PRECISION 12
#define FEATURE_PRESENT_PRECISION 13
#define FEATURE_MESH_FILTER 14
#define FEATURE_GRAPHICS 15
#define FEATURE_SCENE_MSAA 16
#define FEATURE_CUTOUT_AA 17
#define FEATURE_PER_PIXEL 18
#define FEATURE_BLOOM 19
#define FEATURE_GRAPHICS_CAPTURE 20
#define FEATURE_LIVE_AO 21
#define FEATURE_SOFT_PARTICLES 22
#define FEATURE_DISPLAY_GRADE 23
#define FEATURE_SDF_FONT 25
#define FEATURE_LIVE_GRAPHICS_TEST 26
#define FEATURE_EXTENDED_DETAIL 27
#define FEATURE_EXTENDED_LOD 28
#define FEATURE_OBJECT_EFFECT_CAPACITY 30
static u32 graphics_object_effect_capacity=128;
static u32 graphics_distance_scale=100,graphics_dof_scale=100,graphics_low_detail_limit=0,graphics_high_detail_limit=0,graphics_model_capacity=100;
static u32 enabled_features,failed_address,journal_count,writes;
static int feature_enabled(u32 id){return (enabled_features>>id)&1;}
static int write_patch(u32 a,const u8*b,u32 n){writes++;memcpy((void*)(uintptr_t)a,b,n);return 1;}
static int rollback_patches(void){HOST_CHECK(0);return 0;}
'''
installer=(root/'features/graphics_install.inc').read_text();render=(repo/'features/render_install.inc').read_text().split('static int prepare_render')[0]
hooks=sorted({fn for _,fn,_ in rows+mirror_rows+font_rows+material_rows}|{'gd_scene_end','gr_dispatch','hook_scene_precision_create'})
stubs='\n'.join(f'#define {h} 0x{0x20000000+0x100*i:x}' for i,h in enumerate(hooks))+'\n'
# Reference counts are independently derived from each address/role in the imported site inventory.
body=r'''
static const struct {u32 address,kind;} detail[]={
'''+''.join(f'{{0x{a:x},{ {"gd_idx":1,"gd_target":2,"gd_clear":3,"gd_create_vs":4,"gd_create_ps":4}.get(fn,0)} }},\n' for a,fn,sig in rows)+r'''};
int main(int argc,char**argv){
    size_t n=0xab0000;u8*p=mmap((void*)0x400000,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);HOST_CHECK(p==(void*)0x400000);
    FILE*f=fopen(argv[1],"rb");HOST_CHECK(f&&fread(p,1,n,f)==n);fclose(f);u8*orig=malloc(n);HOST_CHECK(orig);memcpy(orig,p,n);
    for(u32 mask=0;mask<4096;mask++){
        /* scene, AF, MSAA, cutout, lighting, bloom, capture */
        enabled_features=0;u32 ids[]={12,14,16,17,18,19,20,21,22,23,25};for(u32 k=0;k<11;k++)if(mask&(1u<<k))enabled_features|=1u<<ids[k];if(feature_enabled(17))enabled_features|=1u<<16;if(feature_enabled(21)||feature_enabled(22))enabled_features|=1u<<18;if(feature_enabled(23))enabled_features|=1u<<12;if(mask&2048)enabled_features|=1u<<FEATURE_LIVE_GRAPHICS_TEST;
        plan_reset();image_base=0x400000;image_size=n;plan_feature=15;writes=0;
        int precision=feature_enabled(12),ms=feature_enabled(16),capture=feature_enabled(20),mesh=feature_enabled(14)||feature_enabled(17)||feature_enabled(18)||capture,bloom=feature_enabled(19);
        int live=feature_enabled(21),soft=feature_enabled(22),grade=feature_enabled(23),geometry=capture||live||soft;
        u32 font=feature_enabled(25),testing=feature_enabled(FEATURE_LIVE_GRAPHICS_TEST);if(testing)ms=bloom=mesh=live=geometry=grade=font=1;u32 want=5*font+precision+2*ms+18*capture+40*(capture||testing)+24*(capture||live)+(geometry||grade||bloom||feature_enabled(18));
        for(u32 i=0;i<COUNT(detail);i++){u32 kind=detail[i].kind,a=detail[i].address;int needed=capture||(font&&a==0x71d582);if(kind==1)needed|=mesh||geometry;if(kind==2)needed|=ms||((geometry||grade)&&a==0x49dc1a)||(PSU_BLOOM_OPTICAL&&bloom&&(a==0x49e218||a==0x49e2d1||a==0x49e4de||a==0x49e4f4))||(precision&&(a==0x49b497||a==0x49b540));if(kind==3)needed|=ms;if(kind==4)needed|=geometry;want+=!!needed;}
        HOST_CHECK(prepare_graphics()==1&&plan_count==want&&!writes&&!memcmp(p,orig,n));
        for(u32 i=0;i<plan_count;i++){PlannedPatch*q=&plan[i];HOST_CHECK(q->feature==15&&(q->length==5||q->length==6||q->length==9||q->length==7||q->length==8));if(q->replacement[0]==0x68){HOST_CHECK(capture&&q->length==5&&q->expected[0]==0x68&&q->replacement[1]==(q->expected[1]&~8u)&&!memcmp(q->replacement+2,q->expected+2,3));}else{HOST_CHECK(q->replacement[0]==0xe8);for(u32 k=5;k<q->length;k++)HOST_CHECK(q->replacement[k]==0x90);}}
        HOST_CHECK(commit_plan()==1);for(u32 i=0;i<plan_count;i++)HOST_CHECK(!memcmp((void*)(uintptr_t)plan[i].site,plan[i].replacement,plan[i].length));memcpy(p,orig,n);
    }
    /* Corrupt every unique byte covered by any graphics guard: no writes. */
    enabled_features=0xffffffffu&~((1u<<FEATURE_EXTENDED_DETAIL)|(1u<<FEATURE_EXTENDED_LOD)|(1u<<FEATURE_OBJECT_EFFECT_CAPACITY));plan_reset();plan_feature=15;HOST_CHECK(prepare_graphics()==1&&plan_count==184);
    u8*covered=calloc(1,n);HOST_CHECK(covered);for(u32 i=0;i<verified_count;i++)for(u32 k=0;k<verified[i].length;k++)covered[verified[i].site-0x400000+k]=1;
    u32 mutations=0;for(u32 k=0;k<n;k++)if(covered[k]){plan_reset();plan_feature=15;writes=0;p[k]^=1;HOST_CHECK(prepare_graphics()==-1&&!writes);p[k]^=1;mutations++;}
    HOST_CHECK(!memcmp(p,orig,n));printf("4096 feature combinations, %u unique guard-byte mutations, actual shared patch plan PASS\n",mutations);return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d);c=tmp/'test.c';c.write_text(head+profile+stubs+(repo/'core/patch_plan.inc').read_text()+render+installer+body)
    img=bytearray(pe.size)
    for _,rva,vs,raw,rs,flags in pe.sections:img[rva:rva+rs]=pe.data[raw:raw+rs]
    mapped=tmp/'image.bin';mapped.write_bytes(img)
    for optical in (0, 1):
        subprocess.run(['cc','-O2','-w',f'-DPSU_BLOOM_TEST_LEGACY={1-optical}','-I',str(repo),'-I',str(root/'features'),str(c),'-o',str(tmp/'test')],check=True)
        subprocess.run([str(tmp/'test'),str(mapped)],check=True)
