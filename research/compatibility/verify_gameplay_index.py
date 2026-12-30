#!/usr/bin/env python3
"""Reproduce gameplay filename associations, not payload or runtime semantics."""
import argparse
from collections import Counter, defaultdict
import gzip
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import zipfile

ZIP_SHA = '9edbb0c99614b920f7a37c9d79021233b953a9ee8ba9ca4e67dbee012fe0ff77'
INDEX_SHA = '49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254'
INDEX_PATH = 'PSU-Archive-Explorer-main/PSU Archive Explorer/Forms/FileIndex/psu_file_index.gz'
ITEM_IDS = ('2c410f933a3857f5807e1c0425e5880d', '6f98632e353c73917956e3a63432b640',
            'aa243ddcea3dab2a7246ceb74dd12da0', 'c350fa9e8747437372770fde752308a5')
ENEMY = re.compile(r'(MotTbl|ActData|AtkDat|DamageData|Se|Param)([A-Za-z][A-Za-z0-9_]*)\.(xnr|snr|unr)', re.I)
FAMILIES = {'mottbl', 'actdata', 'atkdat', 'damagedata', 'se', 'param'}
ZONE = re.compile(r'(zone\d\d)_([a-z]+)\.nbl_ext', re.I)
SET = re.compile(r'set_r(\d+)\.rel', re.I)
SPAWN = re.compile(r'enemy\d\d_\d{4}_r(\d+)\.(?:xnr|rel|snr|unr)', re.I)
LOCALES = {'ae', 'be', 'cs', 'ct', 'f', 'g', 'i', 'j', 'k', 's'}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check_stage_character(archives, directories):
    """Check exact filename cohorts; no decoded reference or version equivalence."""
    stage_core = {'collision.xnr', 'lndcommon.rel', 'lndeffect.rel',
                  'lndenemylight.rel', 'obj_param.xnr', 'obj_particle_info.xnr'}
    stage_extra = {'lndblock.rel', 'nbl_scene_filelist.rel', 'nbl_obj_unit_filelist.rel'}
    stage_names = stage_extra | {'lndroute.rel', 'lndset.rel'}
    stage_counts = Counter(name for names in directories.values()
                           for name in names & stage_names)
    require(stage_counts == {'lndblock.rel': 1150, 'nbl_scene_filelist.rel': 1150,
                             'nbl_obj_unit_filelist.rel': 1150, 'lndroute.rel': 993,
                             'lndset.rel': 388}, 'stage resource totals')
    stages = [(key, names) for key, names in directories.items() if stage_core <= names]
    require(len(stages) == 981 and len({key[0] for key, _ in stages}) == 981,
            'complete stage cohort count')
    require(all(key[1] == '.' and stage_extra <= names and
                all(any(n.endswith(ext) for n in names)
                    for ext in ('.xnj', '.xna', '.xnt', '.xnm', '.xnv'))
                for key, names in stages), 'complete stage dependencies')
    route_sets = Counter(('lndroute.rel' in names, 'lndset.rel' in names) for _, names in stages)
    require(route_sets == {(True, False): 470, (True, True): 388, (False, False): 123},
            'route/set cooccurrence')

    npc_id = '5c2a9f55f6c5267f1307fc13c1734b28'
    npcs = [names for (aid, _), names in directories.items()
            if aid == npc_id and 'npc_param.xnr' in names]
    require(len(npcs) == 279 and all('nbl_obj_npc_filelist.rel' in names and
                all(any(n.endswith(ext) for n in names)
                    for ext in ('.xnj', '.xna', '.xnt', '.xvr')) for names in npcs),
            'NPC dependency cohorts')
    require(sum(any(n.endswith('.xnm') for n in names) for names in npcs) == 261,
            'NPC motion presence')
    require(len(archives[npc_id]) == 4446, 'NPC archive path count')

    large, small = (set(archives[aid]) for aid in
        ('031f0e89486c75f751353f4d82238530', '2934a6c858c48e2015450ff2fed2a275'))
    require(len(large) == 1207 and len(small) == 1129 and small < large and
            all(n.endswith('.nom') for n in large), 'NOM action cohort subset')
    require(len({str(PurePosixPath(n).parent) for n in large}) ==
            len({str(PurePosixPath(n).parent) for n in small}) == 59 and
            {str(PurePosixPath(n).parent) for n in large} ==
            {str(PurePosixPath(n).parent) for n in small}, 'NOM action directories')
    extras = Counter(re.match(r'xf_PlyMotActDat_(\d+)_', n)[1] for n in large - small)
    require(extras == dict(zip(('01','02','03','04','05','06','07','08','09','10','11','12','13','51'),
                               (8,12,6,2,4,6,4,2,8,8,4,2,8,4))), 'NOM action differences')
    player = [set(archives[aid]) for aid in
        ('bec5993e92a6ab228272464acf0b60d1', 'eb1cbb9815e67599d2498577cb5361d0',
         '6f98632e353c73917956e3a63432b640', 'c350fa9e8747437372770fde752308a5')]
    common = set.intersection(*player)
    require(len(common) == 154 and player[0] == player[1] == common and
            sum(n.endswith('.nom') for n in common) == 80 and
            sum(n.startswith('MotTbl_') for n in common) == 62 and
            {'body.xna','PlyLevelParamData.xnr'} <= common and
            player[2] - player[3] == {'faceset.xnr'} and not player[3] - player[2],
            'player common resource cohorts')
    make = [set(archives[aid]) for aid in
            ('44ea783672980671cefa5aabe6b051c4', 'f074667965d06244f65a4225e0ab5d84')]
    require(len(make[0]) == 111 and len(make[1]) == 110 and make[0] - make[1] == {'faceset.xnr'}
            and make[1] <= make[0] and make[0] <= player[2] and make[1] <= player[3],
            'character creation cohort subset')
    require({'partsinfo.xnr', 'looks.xnr', 'figure_male.xnr', 'figure_female.xnr',
             'selectable.xnr', 'PlyMakeCommon.xnt'} <= make[1], 'creation table names')
    room = set(archives['4259e94eed727de0a84956479153b987'])
    require(len(room) == 28 and sum(n.endswith('.nom') for n in room) == 26 and
            {'MotTbl_pemr00_COMMON_M.xnr', 'MotTbl_pemr00_COMMON_W.xnr'} <= room,
            'separate room motion cohort')
    print('PASS: 981 complete stage cohorts; 858 with routes, 388 also with LndSet;')
    print('279 NPC parameter cohorts, 261 with XNM; 1207/1129 action NOM paths;')
    print('154 common player filenames, 111/110 creation files, 26 room NOM paths.')


def check(path, print_enemy_ids=False):
    with path.open('rb') as f:
        require(hashlib.file_digest(f, 'sha256').hexdigest() == ZIP_SHA, 'unexpected source ZIP')
    with zipfile.ZipFile(path) as z:
        raw = z.read(INDEX_PATH)
    require(hashlib.sha256(raw).hexdigest() == INDEX_SHA, 'unexpected index identity')
    archives = json.loads(gzip.decompress(raw))['archives']
    require(len(archives) == 2472 and sum(map(len, archives.values())) == 650082, 'index totals')
    enemies = defaultdict(Counter)
    directories = defaultdict(set)
    zones = defaultdict(lambda: defaultdict(set))
    for aid, paths in archives.items():
        for p in paths:
            f = PurePosixPath(p)
            name = f.name.casefold()
            m = ENEMY.fullmatch(f.name)
            if m:
                prefix, stem, ext = (part.casefold() for part in m.groups())
                enemies[(aid, str(f.parent).casefold(), stem, ext)][prefix] += 1
            directories[(aid, str(f.parent))].add(name)
            m = ZONE.fullmatch(f.parent.name)
            if m and (name == 'script.bin' or SET.fullmatch(name) or SPAWN.fullmatch(name)):
                zone, locale = (part.casefold() for part in m.groups())
                zones[(aid, zone)][locale].add(name)
    complete = [key for key, members in enemies.items() if FAMILIES <= members.keys()]
    require(len(complete) == 136 and len({k[0] for k in complete}) == 136
            and len({k[2] for k in complete}) == 136
            and all(k[3] == 'xnr' and all(enemies[k][p] == 1 for p in FAMILIES) for k in complete),
            'enemy cohort mismatch')
    census = Counter()
    for files in directories.values():
        if 'script.bin' not in files:
            continue
        placement = {int(m[1]) for f in files if (m := SET.fullmatch(f))}
        spawn = {int(m[1]) for f in files if (m := SPAWN.fullmatch(f))}
        census[bool(placement), bool(spawn)] += 1
        if placement and spawn:
            require(placement == spawn, 'placement/spawn suffix set mismatch')
    require(census == {(True, True): 5670, (True, False): 4250, (False, False): 890}, 'script cohort totals')
    script_zones = [v for v in zones.values() if any('script.bin' in fs for fs in v.values())]
    require(len(script_zones) == 1081 and all(set(v) == LOCALES and len({frozenset(fs) for fs in v.values()}) == 1 for v in script_zones),
            'zone localization filename mismatch')
    items = [{PurePosixPath(p).name.casefold() for p in archives[aid]
              if PurePosixPath(p).name.casefold().startswith('item')} for aid in ITEM_IDS]
    require(all(len(s) == 91 and s == items[0] for s in items), 'item cohort mismatch')
    print('PASS: 136 complete enemy cohorts; 10810 script directories; 5670 exact placement/spawn suffix joins;')
    print('1081 ten-locale zone cohorts; four identical 91-name item cohorts.')
    check_stage_character(archives, directories)
    if print_enemy_ids:
        print('outer_id\tdirectory\tcasefolded_stem\textension')
        for key in sorted(complete):
            print('\t'.join(key))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive_explorer_zip', type=Path)
    parser.add_argument('--enemy-ids', action='store_true', help='print complete enemy acquisition cohorts')
    args = parser.parse_args()
    check(args.archive_explorer_zip, args.enemy_ids)
