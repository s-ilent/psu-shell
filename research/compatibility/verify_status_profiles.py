#!/usr/bin/env python3
"""Three-build status-window and icon queue receipts; no runtime admission."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct
from compare_psuc import identity, EXPECTED_SHA, ONLINE_SHA, PSUC_SHA, OFF_RANGE, ON_RANGE, PSUC_RANGE

# Each row: method, length, three VAs, normalized SHA256. Operand rows:
# A = absolute, C = call opcode, V = virtual displacement. Validate each
# operand against all three pinned addresses before normalizing.
BODIES = '''
template 62 5c0ba0 5c1670 5d36c0 c5e6af3b412fb770e8eff80d3106577923ff84b63f71f82f42365c4b01c305d2
append 3b 5c0b60 5c1630 5d3680 b68b5f66bc6c92ea68e4e8d48c93163558a29e8f039194b22b788e64cc04a5b4
A 1 d5e8b8 b64ad8 b9e4d0
stars a3 5c0ee0 5c19b0 5d3a00 1742a3e76c059da1beb7a078a56a25338c559e4b0e850369f73389e4ea58327a
A 9 d5e8b8 b64ad8 b9e4d0
A 8f 909a3c 8f345c 92a09c
C 2c 5c0e10 5c18e0 5d3930
C 46 5c0e10 5c18e0 5d3930
colors ca 5c0e10 5c18e0 5d3930 a0cfe94b4e5ccb55a8f5fe743fdfc6a5b3c51517a7f97aa75df06e2e323bca05
A 4b d5e8b8 b64ad8 b9e4d0
A 59 9a3834 992ccc 9ca784
A 84 909d04 8f3724 92a354
A ad 909d00 8f3720 92a350
C 5d 7eb44c 7ccd74 7f9d44
C 8b 5c0a10 5c14d0 5d3520
C b4 5c0a10 5c14d0 5d3520
geometry 2b2 5c1a00 5c2500 5d4550 e7b0f3ee946eb469a022e373eb4e05e8e8deaf5103b36eebf4b1a5a6954c0739
A 16e 909994 8f33b4 929fe8
A 1ac 909994 8f33b4 929fe8
A 1e3 909994 8f33b4 929fe8
A 223 909994 8f33b4 929fe8
A 238 90998c 8f33ac 929fe0
A 248 90998c 8f33ac 929fe0
A 258 90998c 8f33ac 929fe0
A 268 90998c 8f33ac 929fe0
update 126 5b3cc0 5b47c0 5c6160 60f81c9b9bbaf3e271fb221801bbb52d7aea7fc3d185f3962244a8efed98cdcf
A 25 d5d878 b63a88 b9d478
C 5f 5642a0 564bc0 571190
C 68 5af450 5affc0 5c19b0
C 92 5642a0 564bc0 571190
C 97 5af450 5affc0 5c19b0
C b7 493660 493760 4965c0
C d8 785790 767020 793da0
C fb 785690 766f20 793ca0
V 73 13c 13c 148
V a2 160 160 16c
text_dispatch f 5aeb70 5af6e0 5c1040 cc214294e6a7f277e1e3e13d06305273b5ccf6d8171dd8cb445ebbb5bff570da
V a 154 154 160
draw_dispatch 44 5aeb80 5af6f0 5c1050 76ded7cc87fc11e1e4e03e3125df8002774aaf4b5f076fa0f3fed550287201e3
C 17 7855f0 766e80 793c00
C 25 784170 765a00 792780
C 2f 7855f0 766e80 793c00
V 3e 158 158 164
'''
# Exact independent receipts, including selector tables (item/equip), loop
# tails (low/high atlas), and cast accessor. Do not claim body equivalence.
INDEPENDENT = '''
0 item 5b3320 fe 7f61f3548c4a8006088821b6f5a980cd03c4089451313beebbd9fcac2e9d43c4
1 item 5b3e20 fe c1a8e1cfe4255fb8dc7f3becc8dd70b4b9621afb4b01d7b4bc44777dcf19bffd
2 item 5c5830 de 9064c8a15dfd048611f9ce9a5d93037b7e7cd326fb9dbf00bdd8955b24c27b02
0 equip 5b0ee0 17a 4b2fe72d65a8059490ce8edfbd2f15d8b4f29fb649ebc50c83de6893ecfde54a
1 equip 5b19e0 17a 1a025402a787ce56d0db409bd95cf3a66b2514acc55dc52faf94788312281940
2 equip 5c3410 156 a4f132a27ae3a461a22433178419f5ef9760f35c8a6f9185462ae6d93e224aca
0 low_loop 5c197d 80 eb9c8628bb4f0dbab347ae96651faede5556164efd6700491653c5b28450d71e
1 low_loop 5c2470 87 1b65ceeaad702c9f0908d480912ffb269c767a84e15c0362e8eee01eddf68bc8
2 low_loop 5d44c0 87 13bed589bc4a8ad093aceb5638994e113aaaf23692552e4eb6ad97b624303982
0 high_loop 5c1807 61 6509f3b3022249ce444059d23dbd283b17806b8968473f55cc5705bac2d487d7
1 high_loop 5c22e2 61 341e1c5f70469a505680b890e3c3f6ae0e10fef92db6e282be39c782723ca197
2 high_loop 5d4332 61 1f9906f92425c55428f4eead9fe08ff9608d8f577fe466e8203cf0d3bdae8346
0 cast 785690 14 86b2b4521c6808e07b4eb45174daf4a49f71125252bd680c9d6db7f1eb426460
1 cast 766f20 14 60154fe2ae051ec5cdc5d0c6006f3d0092a035a7c129e5874f0c2cc71f59842c
2 cast 793ca0 14 7df83199cc4c817616d6aecba7e541378a456efe8eb207c2a7e7a4e189783216
2 rating_owner 5c7f10 72 50db53ff19f867f4156304e4ba2abb4d6573d73f7b499ba97e9daea2ab05b2ef
'''
CONSTANTS = '''
909a3c 8f345c 92a09c 00006041
9a3834 992ccc 9ca784 0000803f
909d04 8f3724 92a354 8988883d
909d00 8f3720 92a350 610bb63c
909994 8f33b4 929fe8 0000803f
90998c 8f33ac 929fe0 00000000
909ac0 8f34e0 92a128 0000d842
'''
# Profile values derived from the verified receipts, never from a global delta.
# update, item table, equip table, text dispatcher, graphics dispatcher,
# text slot, graphics slot, item text/draw, equip text/draw, update return,
# queue global, low geometry site, raw site, flush site, queue pushad offset.
PROFILES = '''
5b3cc0 8bdcfc 8bdb54 5aeb70 5aeb80 154 158 5b3020 5b3320 5b0cc0 5b0ee0 5b3d7c d5e8b8 5c19af 5c19c5 5c19d8 10
5b47c0 8a6ab4 8a690c 5af6e0 5af6f0 154 158 5b3b20 5b3e20 5b17c0 5b19e0 5b487c b64ad8 5c24a9 5c24bf 5c24d2 8
5c6160 8d99cc 8d968c 5c1040 5c1050 160 164 5c5530 5c5830 5c31f0 5c3410 5c621c b9e4d0 5d44f9 5d450f 5d4522 8
'''
EDGES = '''
0 5b33e7 5c0ee0
0 5b1029 5c0ee0
1 5b3ee7 5c19b0
1 5b1b29 5c19b0
2 5c58d9 5c7f10
2 5c3538 5c7f10
2 5c7f5b 5d3680
2 5c7f75 5d3a00
0 5c19af 5c1a00
1 5c24a9 5c2500
2 5d44f9 5d4550
0 5c183f 5c1a00
1 5c231a 5c2500
2 5d436a 5d4550
0 5c19c5 71d160
1 5c24bf 719450
2 5d450f 746e20
0 5c19d8 71d9b0
1 5c24d2 719ca0
2 5d4522 747670
0 785699 789190
1 766f29 76a970
2 793ca9 7977d0
'''


def require(ok, why):
    if not ok:
        raise ValueError(why)


def bodies():
    result = []
    for line in BODIES.strip().splitlines():
        k, *fields = line.split()
        if k in ('A','C','V'):
            result[-1]['operands'].append((k, *[int(v,16) for v in fields]))
        else:
            n,*va = [int(x,16) for x in fields[:-1]]
            result.append(dict(name=k,length=n,addresses=va,digest=fields[-1],operands=[]))
    return result


def normalize_body(pe, row, i):
    va = row['addresses'][i]
    data = bytearray(pe.read(va,row['length']))
    occupied = set()
    for kind,offset,*values in row['operands']:
        pos = offset+(kind=='C')
        require(pos+4 <= len(data) and not occupied.intersection(range(pos,pos+4)),row['name']+' operand bounds')
        occupied.update(range(pos,pos+4))
        if kind=='C':
            require(data[offset]==0xe8,row['name']+' call opcode')
            value = va+offset+5+struct.unpack_from('<i',data,pos)[0]
        else:
            value = struct.unpack_from('<I',data,pos)[0]
        require(value==values[i],row['name']+' operand')
        data[pos:pos+4]=bytes(4)
    require(sha256(data).hexdigest()==row['digest'],row['name']+' body')
    return bytes(data)


def exact(pe, va, n, digest):
    require(sha256(pe.read(va,n)).hexdigest()==digest,f'body {va:x}')


def verify(pes):
    rows=bodies()
    for row in rows:
        a,b,c=[normalize_body(pe,row,i) for i,pe in enumerate(pes)]
        require(a==b==c,row['name'])
    for line in INDEPENDENT.strip().splitlines():
        i,name,va,n,digest=line.split()
        exact(pes[int(i)],int(va,16),int(n,16),digest)
    for line in CONSTANTS.strip().splitlines():
        *vas,h=line.split()
        for pe,va in zip(pes,vas):
            require(pe.read(int(va,16),4)==bytes.fromhex(h),'constant '+va)
    for line in EDGES.strip().splitlines():
        i,va,target=[int(v,16) for v in line.split()]
        op,rel=pes[i].unpack('<Bi',va)
        require(op==0xe8 and va+5+rel==target,f'edge {va:x}')
    names='update item_table equip_table text_dispatch draw_dispatch text_slot draw_slot item_text item_draw equip_text equip_draw update_return queue_global low_geometry low_raw flush queue_saved_offset'.split()
    profiles=[]
    for i,line in enumerate(PROFILES.strip().splitlines()):
        pe=pes[i];p=dict(zip(names,[int(x,16) for x in line.split()]))
        for table,txt,draw in [(p['item_table'],p['item_text'],p['item_draw']),(p['equip_table'],p['equip_text'],p['equip_draw'])]:
            for slot,target in [(4,p['update']),(8,p['text_dispatch']),(16,p['draw_dispatch']),(p['text_slot'],txt),(p['draw_slot'],draw)]:
                require(pe.u32(table+slot)==target,'owner slot')
        p['build']=('offline','online','psuc')[i];profiles.append(p)
    require(pes[2].read(0x5c7f46,6)==bytes.fromhex('c7038b040000'),'PSUC additional high-atlas id')
    return profiles


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('offline','online','psuc','output'):
        parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--mutate',action='store_true')
    a=parser.parse_args()
    pes=[identity(a.offline,EXPECTED_SHA,0xab0000,OFF_RANGE),identity(a.online,ONLINE_SHA,0x8be000,ON_RANGE),identity(a.psuc,PSUC_SHA,0x8f5000,PSUC_RANGE)]
    profiles=verify(pes)
    report=dict(schema_version=1,profiles=profiles,common_bodies=bodies(),psuc_extra_high_atlas_id=1163)
    a.output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
    print(f'PASS: {len(bodies())} common bodies, {sum(r["length"] for r in bodies())} bytes per build; 16 independent spans; three verified status/queue maps')
    if a.mutate:
        class Mutated:
            def __init__(self,pe,address):self.pe,self.address=pe,address
            def read(self,va,n):
                data=bytearray(self.pe.read(va,n));off=self.address-va
                if 0<=off<n:data[off]^=1
                return bytes(data)
        count=0
        for row in bodies():
            for i,pe in enumerate(pes):
                for va in range(row['addresses'][i],row['addresses'][i]+row['length']):
                    try:normalize_body(Mutated(pe,va),row,i)
                    except ValueError:count+=1
                    else:raise RuntimeError(f'accepted mutation {va:x}')
        for line in INDEPENDENT.strip().splitlines():
            i,_,va,n,digest=line.split();pe=pes[int(i)];va,n=int(va,16),int(n,16)
            for address in range(va,va+n):
                try:exact(Mutated(pe,address),va,n,digest)
                except ValueError:count+=1
                else:raise RuntimeError(f'accepted mutation {address:x}')
        verify(pes)
        print(f'PASS: {count} individual method/loop byte mutations rejected; clean retry accepted')


if __name__=='__main__':
    main()
