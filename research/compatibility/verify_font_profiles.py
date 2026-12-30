#!/usr/bin/env python3
"""Pinned AOTI font body/ABI receipts and text producer candidates (read-only)."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import struct
from compare_ui_profiles import compare as compare_rtti, identity, EXPECTED_SHA, ONLINE_SHA, OFF_RANGE, ON_RANGE
from map_ui_producers import contexts, normalize, score, verify_edge

ROOT = Path(__file__).resolve().parent
CONSTANTS = '''909ac8 8f34e8 0000803b
909a4c 8f346c 00009041
90998c 8f33ac 00000000
909994 8f33b4 0000803f
909ac4 8f34e4 0000803d
909a14 8f3438 00008043
9099a4 8f33c4 00000040
909afc 8f351c 00008041
8874c4 86ffbc 00002044
9099a0 8f33c0 0000003f
9099f8 8f341c 000080bf
9099a8 8f33c8 0ad7233c'''


def require(ok, why):
    if not ok:
        raise ValueError(why)


def receipts():
    bodies = []
    for line in (ROOT/'font_body_receipts.txt').read_text().splitlines():
        t = line.split()
        if t[0] in ('A','C'):
            bodies[-1]['operands'].append((t[0],*[int(v,16) for v in t[1:]]))
        elif t[0] != 'input_helper':
            name,a,b,n,digest,match,_,end,_,pa,pb = t
            require(match=='True', name)
            bodies.append(dict(name=name,offline=int(a,16),online=int(b,16),length=int(n,16),digest=digest,end=end,padding=[pa,pb],operands=[]))
    require(len(bodies)==10,'body count')
    return bodies


def verify_body(off,on,row):
    a,b,n = (row[k] for k in ('offline','online','length'))
    l,r = bytearray(off.read(a,n)),bytearray(on.read(b,n))
    require(l[-3:].hex()==r[-3:].hex()==row['end'],row['name']+' return')
    require([off.read(a+n,1).hex(),on.read(b+n,1).hex()]==row['padding'],row['name']+' boundary')
    used = set()
    for kind,x,y,*offsets in row['operands']:
        for i in offsets:
            pos = i+(kind=='C')
            require(pos+4<=n and not used.intersection(range(pos,pos+4)),row['name']+' operand overlap')
            used.update(range(pos,pos+4))
            if kind=='C':
                verify_edge(off,a+i,x);verify_edge(on,b+i,y)
            else:
                require((off.u32(a+i),on.u32(b+i))==(x,y),row['name']+' operand')
            l[pos:pos+4]=r[pos:pos+4]=bytes(4)
    require(l==r and sha256(l).hexdigest()==row['digest'],row['name']+' body')


def verify_native(off,on):
    rows=receipts()
    for row in rows:
        verify_body(off,on,row)
    for line in CONSTANTS.splitlines():
        a,b,h=line.split();raw=bytes.fromhex(h)
        require(off.read(int(a,16),4)==on.read(int(b,16),4)==raw,'float constant')
    # The encoded B-table base is biased by the F000 character key.
    table=bytes.fromhex("ffffffffff0000ff04000000ffffffff03000000ffffffff010000000a0000000100000000000000ffffffff090000000a00000013000000ffffffff13000000")
    require(off.read(0x886d30,64)==on.read(0x86f828,64)==table,'B color table')
    require(off.u32(0x8b536c+8)==0x557050 and on.u32(0x89e0d4+8)==0x557b20,'subtitle text slot')
    for pe,a,n,digest in ((off,0x4b78a0,0x1b6,'752b3f37f7c006545c65c2ff074c142827147e21522a28f73dc16fce4cd34c6b'),(on,0x4b7700,0x1b8,'7d31e986ea5aba33a344aa710f72f8e540f413022e93fa3d5cc60fd64540d74c')):
        require(sha256(pe.read(a,n)).hexdigest()==digest,'input helper independent body')
        require(pe.read(a+n,1)==b'\xcc','input helper boundary')
    for a,b,x,y in [(0x4b797f,0x4b77e1,0x4b87c0,0x4b8620),(0x4b7a49,0x4b78ab,0x4b8090,0x4b7ef0)]:
        verify_edge(off,a,x);verify_edge(on,b,y)
    return rows


def compare(offline,online):
    off=identity(offline,EXPECTED_SHA,0xab0000,OFF_RANGE)
    on=identity(online,ONLINE_SHA,0x8be000,ON_RANGE)
    bodies=verify_native(off,on)
    rtti=compare_rtti(offline,online,ROOT.parent/'aoti-offline'/'slots.tsv')
    require(any(p['name']=='.?AVTSubTitle@@' and p['offline_vtable']==0x8b536c and p['online_vtable']==0x89e0d4 and p['hierarchy_matches'] for p in rtti['pairs']),'subtitle owner RTTI')
    groups=[('wrapper',0x5672a0,0x567bc0,276,277),('layout',0x4b8090,0x4b7ef0,51,51),('enqueue',0x4b6f10,0x4b6d70,3,3),('input',0x4b78a0,0x4b7700,None,None)]
    ok={a:n for n,a,b,x,y in groups};nk={b:n for n,a,b,x,y in groups}
    oc=contexts(offline,OFF_RANGE,ok);nc=contexts(online,ON_RANGE,nk)
    exact={}
    for row in bodies:
        for kind,a,b,*offsets in row['operands']:
            if kind=='C' and a in ok:
                for i in offsets:exact[row['offline']+i]=row['online']+i
    sites=[];counts=[]
    for name,a,b,x,y in groups:
        old={s:normalize(c,OFF_RANGE[1],0xeb0000,ok) for s,c in oc[a].items()}
        new={s:normalize(c,ON_RANGE[1],0xcbe000,nk) for s,c in nc[b].items()}
        require(x is None or (len(old),len(new))==(x,y),name+' census')
        counts.append(dict(group=name,offline=len(old),online=len(new)))
        for s in sorted(old):
            ranked=sorted(((score(old[s],v),k) for k,v in new.items()),reverse=True)
            best,t=ranked[0];margin=best[0]-ranked[1][0][0]
            back=sorted(((score(v,new[t]),k) for k,v in old.items()),reverse=True)
            bm=back[0][0][0]-back[1][0][0]
            strong=best[0]>=16 and best[1]>=4 and margin>=4 and back[0][1]==s and bm>=4
            status='verified_body' if s in exact else 'strong_context' if strong else 'unresolved'
            mapped=exact.get(s,t if strong else None)
            verify_edge(off,s,a)
            if mapped is not None:verify_edge(on,mapped,b)
            sites.append(dict(group=name,offline_site=s,online_site=mapped,status=status,context_best=t,context_margin=min(margin,bm)))
        selected=[r['online_site'] for r in sites if r['group']==name and r['online_site'] is not None]
        require(len(selected)==len(set(selected)),name+' duplicate candidate')
    return dict(schema_version=1,offline_sha256=EXPECTED_SHA,online_sha256=ONLINE_SHA,bodies=bodies,counts=counts,sites=sites)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--offline',type=Path,required=True)
    parser.add_argument('--online',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();report=compare(args.offline,args.online)
    args.output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    for group in report['counts']:
        print(group,Counter(r['status'] for r in report['sites'] if r['group']==group['group']))


if __name__=='__main__':
    main()
