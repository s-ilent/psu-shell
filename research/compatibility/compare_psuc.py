#!/usr/bin/env python3
"""Third pinned AOTI-family reference; read-only, never admits patches."""
import argparse
import json
from pathlib import Path
from compare_ui_profiles import (identity, census, key, layout, index, destructor,
                                 EXPECTED_SHA, ONLINE_SHA, OFF_RANGE, ON_RANGE)
from map_ui_producers import verify_edge

PSUC_SHA = 'e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda'
PSUC_RANGE = (0x401000, 0x86b000)


def require(ok, why):
    if not ok:
        raise ValueError(why)


def compare(offline, online, psuc):
    off = identity(offline, EXPECTED_SHA, 0xab0000, OFF_RANGE)
    on = identity(online, ONLINE_SHA, 0x8be000, ON_RANGE)
    client = identity(psuc, PSUC_SHA, 0x8f5000, PSUC_RANGE)
    ci = index(census(client, *PSUC_RANGE))
    require(len(ci) == 1978 and all(len(v) == 1 for v in ci.values()), 'PSUC RTTI census')
    comparisons = {}
    for name, pe, bounds, expected in [('offline', off, OFF_RANGE, (1885,1883,1881,95)),
                                       ('online', on, ON_RANGE, (1886,1885,1883,93))]:
        tables = census(pe, *bounds)
        ai = index(tables)
        pairs = [(v[0], ci[k][0]) for k,v in ai.items() if len(v) == 1 and len(ci.get(k, [])) == 1]
        changed = [key(a) for a,b in pairs if layout(a) != layout(b)]
        new = sorted(set(ci)-set(ai))
        require((len(tables),len(pairs),len(pairs)-len(changed),len(new)) == expected, name+' correspondence')
        require(sorted(changed) == [('.?AVTWindowCharaMakeEdit@@',0,0),('.?AVTWindowCharaMakeEdit@@',32,0)], 'changed editor hierarchy')
        comparisons[name] = dict(vtables=len(tables), matched=len(pairs), matching_hierarchies=len(pairs)-len(changed),
                                 changed_hierarchies=changed, client_only=new, reference_only=sorted(set(ai)-set(ci)))
    project = ci[('.?AVCProject@CSD@Chao@@',0,0)][0]
    require(project['vtable'] == 0x8c7de0 and project['first_method'] == 0x496350, 'CProject identity')
    dtor = destructor(client, project, 0x793380, 0x790f50)
    require(off.read(0x4b6f10,0xe5)==on.read(0x4b6d70,0xe5)==client.read(0x4ba180,0xe5), 'glyph enqueue body')
    require(client.read(0x4ba265,1)==b'\xcc', 'glyph enqueue boundary')
    # Confirm dispatcher offsets from instructions, not assumed slot relocation.
    require(client.read(0x5c1048,6)==bytes.fromhex('ffa060010000'), 'status text dispatch')
    require(client.read(0x5c108c,6)==bytes.fromhex('ffa264010000'), 'status graphics dispatch')
    status = []
    for name,table,text,draw in [('TStatusDispItem',0x8d99cc,0x5c5530,0x5c5830),
                                 ('TStatusDispEquip',0x8d968c,0x5c31f0,0x5c3410)]:
        require(ci[('.?AV'+name+'@@',0,0)][0]['vtable']==table, name+' table')
        for slot,target in [(8,0x5c1040),(16,0x5c1050),(0x154,0x72dc00),(0x158,0x72dc00),(0x160,text),(0x164,draw)]:
            require(client.u32(table+slot)==target, name+' slot')
        status.append(dict(name=name,table=table,text=text,graphics=draw))
    require(client.read(0x72dc00,3)==bytes.fromhex('c20400'), 'old slot stub ABI')
    # The identical wrapper body candidate has a verified inner call target;
    # the new layout body is not covered by the earlier AOTI receipts.
    verify_edge(client,0x5742fa,0x4bb310)
    return dict(psuc_sha256=PSUC_SHA,psuc_vtables=len(ci),comparisons=comparisons,
                project_destructor=dtor,glyph_enqueue=0x4ba180,status=status,
                text_wrapper_candidate=0x5742b0,layout_candidate=0x4bb310)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('offline','online','psuc','output'):
        p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args()
    report=compare(a.offline,a.online,a.psuc)
    a.output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    print('PASS: PSUC RTTI correspondence, CProject deleting destructor, exact enqueue and changed status dispatch slots')


if __name__=='__main__':
    main()
