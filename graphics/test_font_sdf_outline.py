"""PSUSDF3 actual padded tile exchange and geometry helper regression."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib,json,struct,subprocess,sys
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/'tools'))
from pack_rodin_sdf import pack,MAGIC
with TemporaryDirectory() as tmp:
    p=Path(tmp);metrics=struct.pack('>HBHBHBHB',0x20,4,0x41,11,0x42,11,0xe000,16);masks=bytes(range(64))*4
    (p/'metrics').write_bytes(metrics);(p/'bitmap').write_bytes(masks)
    img=Image.new('L',(2048,2048));draw=ImageDraw.Draw(img);draw.rectangle((24,24,40,60),fill=200);draw.rectangle((136,24,152,60),fill=190);img.save(p/'page.png')
    def glyph(i,x):return dict(index=i,kind='sdf',page=0,cell_xywh=[x,0,112,112],plane_xywh=[-6,-6,28,28],source_xywh=[x+24,24,64,64])
    doc=dict(schema=3,profile='aoti-vector-outline',scale=4,spread_native_px=2,pad_native_px=6,em_native_px=16,page_size=2048,encoding='linear R8; 0.5 edge; positive inside',metrics_sha256=hashlib.sha256(metrics).hexdigest(),pages=['page.png'],glyphs=[dict(index=0,kind='blank'),glyph(1,0),glyph(2,112),dict(index=3,kind='native-fallback')])
    manifest=p/'manifest.json';out=p/'psu-font.sdf';manifest.write_text(json.dumps(doc));r=pack(manifest,p/'metrics',p/'bitmap',out);raw=out.read_bytes()
    assert r['matched']==2 and r['native']==2 and struct.unpack_from('<8sII',raw)==(MAGIC,2,12544)
    digest=hashlib.sha256(masks[:64]).digest()[:24]
    assert raw[16:48]==struct.pack('>BBHI',0,11,0x41,1)+digest and raw[48:80]==struct.pack('>BBHI',0,11,0x42,2)+digest
    assert raw[80:80+12544]==img.crop((0,0,112,112)).tobytes() and raw[80+12544:]==img.crop((112,0,224,112)).tobytes()
    assert pack(manifest,p/'metrics',p/'bitmap',out)['sha256']==r['sha256']
    for edit in [lambda d:d.update(scale=2),lambda d:d.update(metrics_sha256='0'*64),lambda d:d['glyphs'][2].update(index=1),lambda d:d['glyphs'].__setitem__(2,glyph(2,0)),lambda d:d['glyphs'].__setitem__(3,glyph(3,224)),lambda d:d['glyphs'][1].update(plane_xywh=[0,0,28,28]),lambda d:d['glyphs'][1].update(cell_xywh=[1,0,112,112]),lambda d:d['pages'].__setitem__(0,'../page.png'),lambda d:d['glyphs'][1].update(source_xywh=[0,0,64,64]),lambda d:d['glyphs'].__setitem__(1,glyph(1,224))]:
        x=json.loads(json.dumps(doc));edit(x);manifest.write_text(json.dumps(x))
        try:pack(manifest,p/'metrics',p/'bitmap',out)
        except ValueError:pass
        else:raise AssertionError('malformed outline accepted')
        assert out.read_bytes()==raw
    exe=p/'test';subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(root/'modules'),str(root/'tests/font_sdf_outline_test.c'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PSUSDF3 deterministic padded pack, native identities and ten malformed-input guards PASS')
