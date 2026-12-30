"""Batch 03: pinned relative-step sites and explicit local consumer receipts.
No modification or execution of the game. Local receipts are not owner closure.
"""
import hashlib,re,struct,subprocess,sys,tempfile
from pathlib import Path
from zipfile import ZipFile
SHA='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
# site:downstream receipt; maximum distance checked below. The opcode at the
# receipt and local instruction span are emitted for human review.
GROUPS={
'L01': '4045dc:4045ef 50abff:50ac12', # global gated accumulation
'L02': '404e8f:404e9e 404f67:404f73 40532b:405337', # previous/current time
'L03': '40b9a3:40b9c5 40bf24:40bf38', # signed angular increments
'L04': '40be54:40be68 4c0940:4c094c', # conditional timers
'L05': '454f89:454fb0', # approach target
'L06': '4721d1:4721e6 472443:472457 47246e:47249d', # global event/forced mode
'L07': '472afe:472b0a 47316b:473171 473445:47344b', # scaled subtraction, cached step, countdown
'L08': '47f184:47f192 55af58:55af73 55af87:55af9e 55b639:55b654 55b668:55b67f 55bcbf:55bcd6 55bcdf:55bcf2 55bcf7:55bd0f 55be8d:55bea4 55beb6:55becd 55bed6:55beed 55bef6:55bf0d 55c008:55c01f 55c072:55c089', # power-based damping
'L09': '48ade7:48ae00 48b274:48b290 48b5df:48b609 48c17d:48c1a0 48c568:48c592', # vector scaling
'L10': '4da0d5:4da0df 4da492:4da4b1 4da630:4da64a 4da6da:4da6f0 4da728:4da733 4da776:4da78a 4da78c:4da7a1 4da818:4da82f 4da860:4da87c 4da887:4da8a0', # normalization and linear damping
'L11': '4dddbf:4dddd0 4dddd8:4ddde7 4dddff:4dde25 4ddf69:4ddf78 4ddf8f:4ddf9e 4ddfb2:4ddfc1 4de0ad:4de0c4 4de132:4de143 4de15a:4de16a 4de17e:4de18e 4de1a2:4de1c1 4de1f2:4de204 4de246:4de256 4de286:4de2a2 4de323:4de335', # shared vector/phase/count family
'L12': '50ac69:50ac85 50aebe:50aecf', # time + vector
'L13': '58c3e3:58c405 58c616:58c628', # coupled scaled delta
'L14': '59270c:59271b 5928de:5928e6 593355:593360', # cached count/ratio
'L15': '59aaba:59aac9 59aae8:59aaf7 59ab12:59ab29 59ac4f:59ac67 59ac82:59ac91', # discrete state age and angle
'L16': '5ad6f8:5ad704 5b6c54:5b6c78', # scaled progression
'L17': '5c0e67:5c0e78 64968d:6496ab', # visits times current relative step
'L18': '5d44a5:5d44bb 5d44d0:5d44e6 5d44fb:5d4514 5d452f:5d454b 5d4566:5d4582 5d459d:5d45b9', # six-channel phase
'L19': '623a11:623a1a 6267b3:6267bc 6273d1:6273e6 628cdb:628ce1', # threshold and countdown
'L20': '648754:648763 648768:648777 648793:64879f 6487b2:6487c1', # state fade
'L21': '69954b:699551 6998bd:6998c3 699c08:699c11 69a991:69a997 6a9407:6a9410', # event countdowns
'L22': '6aa0b5:6aa0c6 6aa0ce:6aa0d4 6aadc0:6aadeb 6abbd6:6abbe7 6abbf8:6abc01 6abe87:6abe98 6abeaa:6abef4', # angular smoothing/cache
'L23': '6b60c9:6b60cf 6b75ee:6b75f4 6becfa:6bed00 6bedc3:6bedc9 6bef24:6bef2a 6bfa6f:6bfa7e 6c03a2:6c03a8', # derived and state countdowns
}

def verify(archive):
    with ZipFile(archive) as z:data=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest()==SHA
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'off.exe';p.write_bytes(data)
        asm=subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(p)],text=True)
    rows=[(int(m[1],16),m[2]) for l in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',l))]
    ins=dict(rows);idx={a:i for i,(a,s) in enumerate(rows)}
    seen=set()
    print('work_id\tsite\treceipt\tlocal_instructions')
    for group,pairs in GROUPS.items():
        for pair in pairs.split():
            a,b=(int(x,16) for x in pair.split(':'))
            assert a not in seen and '0x9a3834' in ins[a] and a<b and b-a<128 and b in idx,(group,pair)
            seen.add(a)
            print(f'{group}\t{a:06x}\t{b:06x}\t'+' | '.join(f'{v:06x} {s}' for v,s in rows[idx[a]:idx[b]+1]))
    assert len(seen)==109
    assert len([a for a,s in rows if '0x9a3834' in s])==193
    # Verify the input snapshot's remaining addresses when supplied, not just count.
    if len(sys.argv)>2:
        expected={int(x,16) for x in Path(sys.argv[2]).read_text().split()}
        assert expected==seen
    def f32(a):return struct.unpack_from('<f',data,a-0x853000+0x451c00)[0]
    assert f32(0x909be4)==128 and f32(0x909c4c)==2048 and f32(0x909f0c)==-32
    assert f32(0x909a68)==8 and f32(0x8969b4)==1.5 and f32(0x909adc)==6
    assert abs(f32(0x909980)-0.1)<1e-8 and f32(0x909994)==1
    assert ins[0x7ebd6a]=='fyl2x' and ins[0x7ebd6c]=='call   0x7f60f0'
    assert ins[0x40b9b6]=='movsx  eax,ax' and ins[0x40b9c5]=='call   0x7eb44c'
    assert ins[0x6abee8]=='mov    eax,0x20' and ins[0x6abec2]=='mov    eax,0xfffff800'
    assert ins[0x59ab0d]=='idiv   ecx' and ins[0x59ab08]=='mov    ecx,0x78'
    assert ins[0x472213]=='call   0x46e630'
    # Pure math counterexamples; not native execution.
    for rate in (60,73,90,97,120,144,165,180,239,240):
        dt=60/rate
        assert abs((0.9**dt)**rate-0.9**60)<1e-14
        if rate>60:assert (1-0.1*dt)**rate>0.9**60
    print('109 exact local receipts; 193 global refs; constants and hazard anchors PASS',file=sys.stderr)

if __name__=='__main__':verify(sys.argv[1])
