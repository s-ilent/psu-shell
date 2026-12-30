"""Extract the exact source strings from this particular decrypted XEX.
Use an output directory outside the repository; do not commit game shader bytes.
"""
import hashlib, json, struct, sys
from pathlib import Path
NAMES = ['vs_textured','ps_modulate','ps_add','ps_four_texture_mean','ps_box4','ps_binomial9','vs_colour','ps_colour','ps_depth_composite','ps_dof_blur9','ps_greyscale','ps_modulate_alt','ps_texture_vertex_alpha']
VADDRS = [0x820124b8,0x82012250,0x82011ff0,0x82011c50,0x82011858,0x82011290,0x82010ef0,0x82010cf0,0x82010940,0x82010338,0x82010078,0x8200fe10,0x8200fb88]
PAIRS = [(6,7),(0,1),(0,2),(0,9),(0,4),(0,8),(0,12),(0,10),(0,11)]
def extract(path, out):
    b=Path(path).read_bytes(); assert hashlib.sha256(b).hexdigest()=='7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4'
    out=Path(out); out.mkdir(parents=True,exist_ok=True); entries=[]
    for i,(n,a) in enumerate(zip(NAMES,VADDRS)):
        p=0x710e8c+4*i; assert struct.unpack_from('>I',b,p)[0]==a
        f=a-0x82000000+0x3000; s=b[f:b.index(b'\0',f)]; assert b'main' in s
        (out/(n+'.hlsl')).write_bytes(s)
        entries.append(dict(name=n,source_va=hex(a),file_offset=hex(f),pointer_va=hex(0x82715e8c+4*i),pointer_file_offset=hex(p),length=len(s),sha256=hashlib.sha256(s).hexdigest()))
    constants={hex(a):struct.unpack_from('>f',b,a-0x82000000+0x3000)[0] for a in [0x82012988,0x8201298c,0x82012990,0x82012994,0x82000e44,0x82005128,0x820009f0]}
    return dict(sources=entries, pairs=[dict(slot=i,va=hex(0x828f7af0+12*i),vs=NAMES[v],ps=NAMES[p]) for i,(v,p) in enumerate(PAIRS)], constants=constants)
if __name__=='__main__':
    print(json.dumps(extract(sys.argv[1],sys.argv[2]),indent=2))
