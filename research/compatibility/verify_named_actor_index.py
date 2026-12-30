#!/usr/bin/env python3
"""Verify named actor, room, vehicle and shared-model filename cohorts."""
import argparse
from collections import defaultdict
import csv
import gzip
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import zipfile

from verify_gameplay_index import ZIP_SHA, INDEX_SHA, INDEX_PATH, require


def check(path, manifest):
    require(hashlib.sha256(path.read_bytes()).hexdigest() == ZIP_SHA, 'source ZIP identity')
    with zipfile.ZipFile(path) as z:
        raw = z.read(INDEX_PATH)
        require(hashlib.sha256(raw).hexdigest() == INDEX_SHA, 'index identity')
        archives = json.loads(gzip.decompress(raw))['archives']
        skeleton = z.read('PSU-Archive-Explorer-main/PSULib/FileClasses/Characters/VanillaPSUSkeleton.cs')
    with manifest.open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    ids = {row['filename']: row['archived_aoti_id'] for row in rows}
    require(len(ids) == len(rows) == len(set(ids.values())), 'duplicate manifest identity')

    def members(name):
        paths = archives[ids[name]]
        require(len(set(paths)) == len(paths), name + ': duplicate path')
        return set(paths)

    def actor_ids(paths, pattern):
        result = {}
        for p in paths:
            m = re.fullmatch(pattern, p)
            require(m is not None and m[1] not in result, 'actor filename/ID')
            result[m[1]] = p
        return result

    story = {f'a{i:02}' for i in range(42)}
    partner = {f'p{i:02}' for i in range(1, 31)}
    actors = story | partner
    actor_sets = {}
    for archive, prefix, expected in [('chara', 'Chara', actors),
                                      ('itempack', 'Item', actors),
                                      ('param', 'Param', actors),
                                      ('result', 'Result', story)]:
        data = actor_ids(members(f'ga_apc_{archive}.nbl'), rf'{prefix}_([ap]\d{{2}})(?:_[^/]+)?\.xnr')
        require(data.keys() == expected, archive + ': actor IDs')
        actor_sets[archive] = data
    for k in ('itempack', 'param', 'result'):
        diff = {i for i, p in actor_sets[k].items()
                if p.split('_', 1)[1] != actor_sets['chara'][i].split('_', 1)[1]}
        require(diff == {'a34', 'a35'}, k + ': actor suffix difference')
    locales = ('AE', 'BE', 'CS', 'CT', 'F', 'G', 'I', 'J', 'K', 'S')
    require(members('ga_apc_text.nbl') == {f'ApcText_{lang}.bin' for lang in locales}, 'APC text')
    word_count = 0
    for lang in locales:
        data = actor_ids(members(f'ga_apc_words_{lang}.nbl'), rf'Words_([ap]\d{{2}})(?:_[^/]+)?_{lang}\.bin')
        require(data.keys() == (actors if lang in ('AE', 'F', 'G', 'J') else actors - {'p28'}), lang + ': actor words')
        word_count += len(data)
    require(word_count == 714 and members('ga_apc_EneInfo.nbl') == {'ga_apc_EneInfo.xnr'}, 'APC totals')

    require(members('xf_myroom.afs') == {f'xf_myroom_{lang}.nbl_ext/MyRoomText_{lang}.bin' for lang in locales}
            | {'xx_object_info.nbl_ext/x_myroom_obj_info.bin'}, 'room data')
    for name, count, dirs, model, bone, material, dat in [
        ('xf_myroom_common.afs', 122, 22, 22, 7, 6, 0),
        ('xf_myroom_effect.afs', 159, 27, 13, 1, 12, 15),
        ('xf_myroom_objpack.afs', 2555, 289, 289, 126, 103, 0),
    ]:
        paths = members(name)
        groups = defaultdict(set)
        for p in paths:
            f = PurePosixPath(p)
            groups[str(f.parent)].add(f.suffix)
        require(len(paths) == count and len(groups) == dirs, name + ': totals')
        require(tuple(sum(ext in g for g in groups.values()) for ext in ('.xnj', '.xnm', '.xnv', '.dat'))
                == (model, bone, material, dat), name + ': group families')
        require(all(p[:-4] + '.xnt' in paths for p in paths if p.endswith('.dat')), name + ': effect pairs')
        if name == 'xf_myroom_objpack.afs':
            require(all({'.xnj', '.xnt', '.xvr'} <= g for g in groups.values()), 'room model dependencies')

    for kind, count, effects in [('airboard', 16, 3), ('bike', 34, 7), ('bike_w', 35, 7), ('horse', 19, 2), ('tank', 28, 5)]:
        paths = members(f'ss_vehicle_{kind}.nbl')
        param = 'vehicle_' + kind.removesuffix('_w') + '_param.xnr'
        require(len(paths) == count and {p for p in paths if p.endswith('.xnr')} == {param}, kind + ': parameter')
        dat = {p for p in paths if p.endswith('.dat')}
        require(len(dat) == effects and all(p[:-4] + '.xnt' in paths for p in dat), kind + ': effect pairs')
    require(members('ss_vehicle_bike_w.nbl') == members('ss_vehicle_bike.nbl') | {'eff_en_com_ti04.xvr'}, 'bike variant')

    require(members('ss_pa_evolution.nbl') == {'Evo_param.xnr'}, 'evolution parameter')
    pa = {f'{family}_{i:03}' for family, values in [('01', range(2)), ('02', range(2, 4)),
           ('03', range(4, 11)), ('04', [959, 963, *range(969, 1000)])] for i in values}
    require({m[1] for name in ids if (m := re.fullmatch(r'ss_pa_xxx_(\d\d_\d{3})_00\.nbl', name))} == pa,
            'partner-model archive names')
    total = 0
    verbs = 'wai ready ama an1 an2 ask bow cry exp nod per reg sal suc sur tea rtn'.split()
    for key in pa:
        paths = members(f'ss_pa_xxx_{key}_00.nbl')
        stem = 'pa_xxx_' + key + ('' if key == '03_010' else '_00')
        require({p for p in paths if p.endswith(('.xna', '.xnj', '.xnt'))} ==
                {stem + '.' + ext for ext in ('xna', 'xnj', 'xnt')}, key + ': model names')
        expected = {f'pa_mot{i:02}_{v}_{key}.xnm' for i, v in enumerate(verbs if key.startswith('04') else verbs[:1], 1)}
        if key == '04_974':
            expected.remove('pa_mot17_rtn_04_974.xnm')
            expected.add('pa_mot17_tea_04_974.xnm')
        require({p for p in paths if p.endswith('.xnm')} == expected, key + ': motion names')
        total += len(paths)
    require(len(pa) == 44 and total == 867, 'partner model totals')
    lod = [members(f'xf_playerlod_{i:02}.nbl') for i in range(1, 4)]
    common = set.intersection(*lod)
    require(len(common) == 9 and all(p - common == {f'lo_model_c_{i:02}.xvr'} for i, p in enumerate(lod, 1)), 'offline LOD family')
    online = members('xf_playerlod_online.nbl')
    require(len(online) == 12 and set.intersection(common, online) == {'Idle.xnm', 'Walk.xnm'}, 'online LOD family')

    require(members('ga_CommonModel.nbl') == {'Cylinder_model.xnj', 'NullModel.xnj', 'Sphere_model.xnj'}, 'common models')
    shared = members('ga_CommonModelSu.nbl')
    drops = {p for p in shared if p.startswith('ob_xxx_drop') and p.endswith('.xnj')}
    require(len(shared) == 125 and len(drops) == 29 and all(p[:-4] + '.xnt' in shared for p in drops), 'drop models')
    require(members('de_ItemPack.nbl') == {'itemPartsParam.xnr', 'itemSuitParam.xnr', 'playerItemPack.xnr'}, 'item pack')
    require(members('de_SoundData.nbl') == {'PLAYER.dat', 'SYSTEM.dat'}, 'common sound data')
    require(members('xf_shop_window.nbl') == {'shop_window.rel'}, 'shop layout')
    require(hashlib.sha256(skeleton).hexdigest() == '1712f89cefef962ed6c88761691ce9d7146cd366866c1a9bdbe45dba9f52428a', 'skeleton source identity')
    pairs = [(int(i), int(p)) for i, p in re.findall(rb'AddBone\(xnj, (\d+), (-?\d+),', skeleton)]
    require(pairs == list(enumerate([-1,0,1,2,3,4,2,6,7,1,9,10,11,12,11,14,15,16,17,11,19,20,21,22,10,10,9,0])), 'skeleton parent table')
    print('PASS: 72 actor IDs, 42 result IDs, 714 localized words members;')
    print('338 room common/effect/object directories; 5 vehicle archives;')
    print('44 partner-model archives; four player LOD archives;')
    print('29 shared drop-model pairs; 28 source skeleton parents.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive_explorer_zip', type=Path)
    parser.add_argument('--manifest', type=Path, default=Path(__file__).resolve().parents[2] / 'docs/research/archive-aoti-resource-identities.tsv')
    args = parser.parse_args()
    check(args.archive_explorer_zip, args.manifest)
