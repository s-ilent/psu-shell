"""Exercise deployment filesystem semantics with synthetic pinned payloads."""
import hashlib
import os
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/audio'))
import deploy_dsoal as d

PAIR = {'dsound.dll': b'wrapper', 'dsoal-aldrv.dll': b'driver'}
CONFIG = {'speakers': b'[general]\n', 'headphones': b'[general]\nstereo-encoding=hrtf\n'}
NOTICES = {'Documentation/DSOAL-License.txt': b'notice', 'Documentation/OpenALSoft-License.txt': b'notice2'}


def payload(raw, mode):
    assert raw == b'archive'
    return {**PAIR, 'alsoft.ini': CONFIG[mode], **NOTICES}


def reject(fn):
    try:
        fn()
    except (ValueError, OSError):
        return
    raise AssertionError('expected refusal')


def run():
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        archive = base / 'DSOAL.zip'
        archive.write_bytes(b'archive')
        root = base / 'game'
        root.mkdir()
        exe = root / 'PsuIlluminusOff.exe'
        exe.write_bytes(b'not executed')
        assert d.game_root(exe) == root
        assert d.status(root)['state'] == 'stock'
        for name in d.FILES:
            path = root / name
            path.write_bytes(b'user file')
            assert d.status(root)['state'] == 'foreign-or-unmanaged'
            reject(lambda: d.install(root, archive, 'headphones'))
            reject(lambda: d.remove(root))
            assert path.read_bytes() == b'user file'
            path.unlink()
        assert d.install(root, archive, 'headphones')['mode'] == 'headphones'
        assert d.select(root, archive, 'speakers')['mode'] == 'speakers'
        assert d.select(root, archive, 'speakers')['mode'] == 'speakers'
        assert d.select(root, archive, 'headphones')['mode'] == 'headphones'
        reject(lambda: d.install(root, archive, 'headphones'))
        for name in d.FILES:
            path = root / name
            original = path.read_bytes()
            path.write_bytes(b'changed')
            reject(lambda: d.select(root, archive, 'speakers'))
            reject(lambda: d.remove(root))
            assert path.read_bytes() == b'changed'
            assert all((root / n).exists() for n in d.FILES)
            path.write_bytes(original)
        assert d.remove(root)['state'] == 'stock'
        assert not any((root / n).exists() for n in d.FILES)
        assert d.install(root, archive, 'speakers')['mode'] == 'speakers'
        (root / 'dsoal-aldrv.dll').unlink()
        assert d.status(root)['state'] == 'incomplete'
        assert d.remove(root)['state'] == 'stock'
        real = d.exclusive_publish
        for fail_name in d.FILES:
            def fail(folder, path, data):
                if path.name == fail_name:
                    raise OSError('injected publication failure')
                real(folder, path, data)
            with patch.object(d, 'exclusive_publish', fail):
                reject(lambda: d.install(root, archive, 'headphones'))
            assert not any((root / n).exists() for n in d.FILES)
            assert d.remove(root)['state'] == 'stock'
        extra = root / d.OWNER / 'foreign.txt'
        extra.write_bytes(b'user')
        reject(lambda: d.install(root, archive, 'speakers'))
        assert extra.read_bytes() == b'user'
        extra.unlink()
        assert d.install(root, archive, 'headphones')['mode'] == 'headphones'
        old_replace = os.replace
        with patch.object(d.os, 'replace', side_effect=OSError('locked file')):
            reject(lambda: d.select(root, archive, 'speakers'))
        assert d.status(root)['mode'] == 'headphones'
        assert d.remove(root)['state'] == 'stock'
        assert exe.read_bytes() == b'not executed'
        if os.name != 'nt':
            foreign = base / 'foreign.dll'
            foreign.write_bytes(PAIR['dsound.dll'])
            (root / 'dsound.dll').symlink_to(foreign)
            reject(lambda: d.install(root, archive, 'headphones'))
            assert foreign.read_bytes() == PAIR['dsound.dll']
            (root / 'dsound.dll').unlink()


if __name__ == '__main__':
    with patch.object(d, 'inspect_archive', payload), \
         patch.object(d, 'PAIR', {n: d.digest(v) for n, v in PAIR.items()}), \
         patch.object(d, 'CONFIG', {n: d.digest(v) for n, v in CONFIG.items()}):
        run()
    print('DSOAL deployment: install/select/remove/reinstall, collisions, modification, partial install, rollback and symlink checks PASS')
