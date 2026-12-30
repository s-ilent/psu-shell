"""Synthetic outline-bake exchange and native SHA lookup tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib, json, struct, subprocess, sys
from PIL import Image
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/'tools'))
from pack_font_sdf import pack, MAGIC

with TemporaryDirectory() as t:
    p=Path(t); img=Image.new('L',(240,80)); img.paste(20,(0,0,80,80)); img.paste(200,(80,0,160,80)); img.paste(20,(160,0,240,80)); img.save(p/'atlas.png')
    key=lambda i:hashlib.sha256(bytes([i])*400).hexdigest()
    def record(id, k, x, status='matched'):
        return dict(native_font_id=0,native_glyph_id=id,variant=0,native_alpha_sha256=key(k),status=status,page=0,rect=[x,0,80,80])
    doc=dict(schema_version=1,encoding=dict(cell_size=20,tile_size=80,distance_range_native=4,positive_inside=True),pages=[dict(filename='atlas.png',width=240,height=80,sha256=hashlib.sha256((p/'atlas.png').read_bytes()).hexdigest())],glyphs=[record(0,0,0),record(1,0,160),record(2,85,0),record(3,85,80),record(4,170,80),record(5,170,0,'missing'),record(6,255,80)])
    m=p/'manifest.json';o=p/'font.sdf';m.write_text(json.dumps(doc));r=pack(m,o);data=o.read_bytes();assert r['accepted_keys']==2 and r['rejected_keys']==2
    assert struct.unpack_from('<8sII',data)==(MAGIC,2,6400)
    expect=sorted([(bytes.fromhex(key(0)),20),(bytes.fromhex(key(255)),200)])
    for i,(k,c) in enumerate(expect):assert data[16+32*i:48+32*i]==k and data[80+6400*i:80+6400*(i+1)]==bytes([c])*6400
    assert pack(m,o)['sha256']==r['sha256']
    for edit in [lambda d:d['glyphs'][0].update(native_alpha_sha256=None),lambda d:d['glyphs'][0].update(rect=[200,0,80,80]),lambda d:d['pages'][0].update(sha256='0'*64),lambda d:d['glyphs'].append(d['glyphs'][0])]:
        x=json.loads(json.dumps(doc));edit(x);m.write_text(json.dumps(x))
        try:pack(m,o)
        except ValueError:pass
        else:raise AssertionError('malformed bake accepted')
        assert o.read_bytes()==data
    c=p/'test.c'
    c.write_text(r'''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
typedef uint32_t u32;typedef uint8_t u8;
#include "font_sdf_pack.inc"
int main(){u8 a[400],h[32],keys[96]={0},header[16]={'P','S','U','S','D','F','1',0,3,0,0,0,0,25,0,0};for(u32 j=0;j<1024;j++){for(u32 i=0;i<400;i++)a[i]=(u8)(85*((i*17+j*13+(i*j>>3))%4));fs_hash(a,h);for(u32 i=0;i<32;i++)printf("%02x",h[i]);puts("");}keys[32]=1;keys[64]=2;HOST_CHECK(fs_pack_header(header)==3&&fs_pack_keys(keys,3));for(int i=0;i<3;i++)HOST_CHECK(fs_pack_find(keys,3,keys+32*i)==i);keys[64]=1;HOST_CHECK(!fs_pack_keys(keys,3));header[12]=1;HOST_CHECK(!fs_pack_header(header));}
''')
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(c),'-o',str(p/'test')],check=True)
    out=subprocess.check_output([str(p/'test')],text=True).splitlines()
    assert out==[hashlib.sha256(bytes(85*((i*17+j*13+(i*j>>3))%4) for i in range(400))).hexdigest() for j in range(1024)]
print('Synthetic pack and 1024 native-cell SHA256 cases PASS')
