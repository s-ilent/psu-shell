"""Verify pinned startup lifecycle receipts and generate a per-key policy matrix."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import csv
import hashlib
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from verify_settings_native import mapped, OFF_SHA

SPANS = '''startup_config 00761173 9 e9533916b54df525943f98b90ecf5235aef7d89b35024352ec441e3d6dfa0f89
keyboard_init 004bb1a0 54 92de97c5ae47802491d18f4656202129263fdf75f9a4021401ed9f1177bc4f09
gamepad_init 00777bf0 102 6c413e5c325efdaac5ef6d071613f7038f42f6969c7a0abb5537d722275396db
button_map 00778740 188 6d0842c6bd560a896116b1354aa4bef8fa11ca97f2c2f81d0878485959bd2833
axis_map 00778800 110 658eff664d6f630debba79166d0eab00e7f20e18e09b4a66760ff52a40ce2dcf
presentation_zero 0075f1d1 17 53f8576e92a589ee0dcfe47da8c3e3614d038e7cd20512b38a26a0e83d581cf1
device_probe 0075fcd8 122 cbeeb5c86912c2b66a59e0c5836237cd4d3185349cd223efc83fb028e251983b
device_final 0075fd52 110 ada9cbbfc9be59fbe1272f8516e58128cf20d3722ccf78886d580085168be752
audio_apply 005ccf75 79 a20b521c917e12ee35c5b6ff34da2384c5fdc60a6766f547c2a1b72888534bfc'''
CALLS = [(0x761173,0x758510),(0x758527,0x758540),(0x758635,0x7587e0),
         (0x476e11,0x5cb560),(0x476e9a,0x4bb1a0),(0x4bb1c0,0x758530),
         (0x4bb1cb,0x4bbd60),(0x773279,0x777bf0),(0x777c10,0x778740),
         (0x777c1c,0x778800),(0x778790,0x758530),(0x778813,0x758530),
         (0x7610f3,0x75f430),(0x75f4a9,0x75fa90),(0x75fd52,0x758530),
         (0x477045,0x5ccd30),(0x5ccf89,0x753ed0),(0x5ccf9a,0x753ea0),
         (0x5ccfa2,0x7545f0),(0x5ccfb2,0x7545c0)]
MASKS = (1,2,4,8,0x10,0x20,0x100,0x200,0x400,0x800,0x40,0x80,
         0x10000000,0x80000000,0x20000000,0x40000000,0,0,0,0)

# Policies are conservative design recommendations, not verified live features.
# Each group maps to (native lifecycle, prospective boundary, acceptance case).
GROUPS = [
    ('screen', 'RESOLUTION WINDOW_MODE VSYNCWAIT', 'device_creation', 'device_recreation', 'D1'),
    ('screen', 'COLOR_MODE WORDWRAP', 'unresolved', 'none', 'D2'),
    ('performance', 'INT', 'startup_timing', 'track_b_timing_owner', 'G1'),
    ('performance', 'RATE CALC_MOTION LOW_TEX MIPMAP ANISOTROPIC_FILTER', 'resource_loading', 'resource_rebuild', 'G2'),
    ('performance', 'CLIPPING_SCENE CLIPPING_OBJECT CLIPPING_ENEMY LOD0 LOD1 LODBUF', 'scene_model_init', 'track_c_resource_owner', 'G3'),
    ('performance', 'POSTEFFECT SHADOW_LEVEL', 'effect_resource_init', 'track_c_resource_owner', 'G4'),
    ('performance', 'CLIPPING_PLAYER ANTIALIASING SHADOW_OBJ SHADOW_TARGET', 'unresolved', 'none', 'G5'),
    ('system', 'MOUSE_OPERATION', 'runtime_flag', 'track_d_input_tick_candidate', 'I1'),
    ('system', 'CHATLOG', 'log_owner_init', 'log_owner_rebuild', 'S1'),
    ('system', 'LANGUAGE', 'language_asset_init', 'resource_rebuild', 'S2'),
    ('system', 'VER SERVERSAVE', 'unresolved', 'none', 'X1'),
    ('system', 'PASSWORD', 'legacy_account_gate', 'none', 'X1'),
    ('sound', 'BGM SE', 'startup_audio_apply', 'track_h_native_setter_candidate', 'A1'),
    ('sound', 'STICKY_FOCUS BUFFER_TYPE', 'audio_buffer_creation', 'audio_owner_rebuild', 'A2'),
    ('path', 'MEDIA_PATH MOVIE_PATH BACKUP_PATH', 'resource_path_init', 'resource_rebuild', 'P1'),
    ('path', 'LOG_PATH SCREENSHOT_PATH', 'directory_init_file_use', 'file_owner_rebuild', 'P2'),
]


def policy(section, key):
    if section == 'keyboard':
        return ('keyboard_init', 'none' if key == 'PL_VEHICLE_ATK' else 'binding_rebuild', 'I2')
    if section == 'gamepad1':
        return ('native_pad_init', 'binding_rebuild', 'I3')
    if section == 'server':
        return ('unresolved', 'none', 'X1')
    matches = [(stage, boundary, case) for s, keys, stage, boundary, case in GROUPS
               if section == s and key in keys.split()]
    assert len(matches) == 1, (section, key)
    return matches[0]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for line in SPANS.splitlines():
        label, va, n, digest = line.split()
        assert hashlib.sha256(read(int(va,16),int(n))).hexdigest() == digest, label
    for site, target in CALLS:
        op, rel = struct.unpack('<Bi', read(site,5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    assert struct.unpack('<20I',read(0x85a4c0,80)) == MASKS
    # Model the observed ordered assignment loop, including zero masks.
    def bindings(values):
        assert len(values) == len(MASKS)
        out = [0]*28
        for value, mask in zip(values,MASKS):
            if 1 <= value <= 28:
                out[value-1] = mask
        return out
    assert bindings([1,2]+[0]*18)[:2] == [1,2]
    assert bindings([1,1]+[0]*18)[0] == 2
    assert bindings([1]+[0]*15+[1,0,0,0])[0] == 0
    assert bindings([28,29,-1]+[0]*17)[27] == 1
    print('Lifecycle: 9 spans, 20 calls, 20 mask entries and 4 mapping examples PASS',file=sys.stderr)


def matrix():
    with (ROOT/'research/aoti-offline/settings-coverage.tsv').open(encoding='utf-8',newline='') as f:
        rows = list(csv.DictReader(f,delimiter='\t'))
    keys = {(r['section'],r['key']) for r in rows}
    assert len(rows) == len(keys) == 95
    with (ROOT/'settings/settings.tsv').open(encoding='utf-8',newline='') as f:
        exposed = {(r[1],r[2]) for r in csv.reader(f,delimiter='\t') if r}
    assert len(exposed) == 74
    assert exposed == {(r['section'],r['key']) for r in rows if r['editor_exposed']=='yes'}
    print('section\tkey\texposed\tpersisted_apply_policy\tnative_lifecycle\tprospective_boundary\tacceptance_case')
    for r in rows:
        section,key = r['section'],r['key']
        stage,boundary,case = policy(section,key)
        # Hidden fields are preserved, never offered as session controls.
        visible = r['editor_exposed']
        print(section,key,visible,'restart' if visible=='yes' else 'preserve_only',stage,
              boundary if visible=='yes' else 'none',case,sep='\t')
    print('Lifecycle matrix: 95 unique keys, 74 exposed, 21 preserve-only PASS',file=sys.stderr)


if __name__ == '__main__':
    verify(sys.argv[1])
    matrix()
