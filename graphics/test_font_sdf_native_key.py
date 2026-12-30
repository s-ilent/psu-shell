"""Native identity pack, synthetic collision cases and native cache mapping."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib,json,struct,subprocess,sys
from PIL import Image
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/'tools'))
from pack_font_sdf import pack,NATIVE_MAGIC
with TemporaryDirectory() as tmp:
    p=Path(tmp);img=Image.new('L',(160,80));img.paste(64,(0,0,80,80));img.paste(192,(80,0,160,80));img.save(p/'atlas.png')
    digest=hashlib.sha256(bytes((i*17)&255 for i in range(64,128))).hexdigest()
    def record(row,key,rect,status='matched'):
        return dict(native_font_id=0,native_glyph_id=row,variant=0,native_key=key,native_width=11,native_bitmap_sha256=digest,page=0,rect=rect,status=status)
    doc=dict(schema_version=1,lookup='native-mode0-v2',encoding=dict(cell_size=20,tile_size=80,distance_range_native=4,positive_inside=True),pages=[dict(filename='atlas.png',width=160,height=80,sha256=hashlib.sha256((p/'atlas.png').read_bytes()).hexdigest())],glyphs=[record(1,0x41,[0,0,80,80]),record(3,0x3042,[80,0,80,80]),record(4,0x3043,None,'missing')])
    doc['glyphs'][2]['native_bitmap_sha256']=None
    m=p/'manifest.json';o=p/'font.sdf';m.write_text(json.dumps(doc));r=pack(m,o);data=o.read_bytes();assert struct.unpack_from('<8sII',data)==(NATIVE_MAGIC,2,6400)
    assert data[16:48]==struct.pack('>BBHI',0,11,0x41,1)+bytes.fromhex(digest)[:24]
    assert data[48:80]==struct.pack('>BBHI',0,11,0x3042,3)+bytes.fromhex(digest)[:24]
    assert data[80:6480]==bytes([64])*6400 and data[6480:]==bytes([192])*6400
    assert r['accepted_keys']==2 and r['rejected_keys']==1
    for edit in [lambda d:d['glyphs'][0].update(variant=1),lambda d:d['glyphs'][0].update(native_bitmap_sha256=None),lambda d:d['glyphs'][1].update(native_key=0x41),lambda d:d['glyphs'][0].update(native_width=256)]:
        x=json.loads(json.dumps(doc));edit(x);m.write_text(json.dumps(x))
        try:pack(m,o)
        except ValueError:pass
        else:raise AssertionError('invalid identity accepted')
        assert o.read_bytes()==data
    exe=p/'native';subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests/font_sdf_native_key_test.c'),'-o',str(exe)],check=True)
    assert subprocess.check_output([str(exe)],text=True).strip()==data[16:48].hex()
print('PSUSDF2: same bitmap fingerprint, distinct identities and tiles; native key mock and malformed identity rejection PASS')
