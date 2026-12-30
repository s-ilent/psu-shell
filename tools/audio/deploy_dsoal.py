"""Reversible app-local DSOAL deployment from the maintainer's pinned upstream ZIP.

Run only with the game stopped. No executable patch, system changes or redistribution.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import tempfile

from stage_dsoal import inspect_archive, require, SHA256, RELEASE
from verify_dsoal_pair import PAIR, CONFIG

OWNER = 'PSU-DSOAL'
MARKER = 'deployment.json'
FILES = ('alsoft.ini', 'dsoal-aldrv.dll', 'dsound.dll')  # loader last on install


def digest(data):
    return hashlib.sha256(data).hexdigest()


def present(path):
    return os.path.lexists(path)


def ordinary(path, directory=False):
    st = path.lstat()
    require(not getattr(st, 'st_file_attributes', 0) & 0x400,
            'reparse point: ' + str(path))
    require(stat.S_ISDIR(st.st_mode) if directory else stat.S_ISREG(st.st_mode),
            'unexpected file type: ' + str(path))


def checksum(path):
    ordinary(path)
    require(path.stat().st_size <= 64 * 1024 * 1024, 'oversized file: ' + str(path))
    return digest(path.read_bytes())


def pinned(name, sha):
    return sha in CONFIG.values() if name == 'alsoft.ini' else PAIR[name] == sha


def game_root(exe):
    exe = Path(exe).absolute()
    ordinary(exe)
    require(exe.suffix.lower() == '.exe', 'select the game executable')
    return exe.parent.resolve(strict=True)


def owner_record():
    return {'format': 1, 'release': RELEASE, 'archive_sha256': SHA256,
            'pair_sha256': PAIR, 'config_sha256': CONFIG}


def owned(root):
    folder = root / OWNER
    ordinary(folder, directory=True)
    marker = folder / MARKER
    ordinary(marker)
    require(marker.stat().st_size < 4096, 'invalid deployment record')
    require(json.loads(marker.read_text(encoding='utf-8')) == owner_record(),
            'unknown deployment record; no changes made')
    return folder


def check_files(root, allow_missing=False):
    found = {}
    for name in FILES:
        path = root / name
        if not present(path) and allow_missing:
            continue
        require(present(path), 'missing managed file: ' + name)
        sha = checksum(path)
        require(pinned(name, sha), 'modified or foreign file: ' + name)
        found[name] = sha
    return found


def payload(archive, mode):
    data = inspect_archive(Path(archive).read_bytes(), mode)
    for name in FILES:
        require(digest(data[name]) == (CONFIG[mode] if name == 'alsoft.ini' else PAIR[name]),
                'unexpected pinned file: ' + name)
    return data


def exclusive_publish(folder, path, data):
    # A completed, same-volume temporary file is published without overwriting.
    # Hard links are supported on NTFS. Unsupported filesystems fail closed.
    with tempfile.NamedTemporaryFile(dir=folder, delete=False) as f:
        temp = Path(f.name)
        try:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        except BaseException:
            f.close()
            temp.unlink()
            raise
    try:
        os.link(temp, path)
    finally:
        temp.unlink()


def install(root, archive, mode):
    data = payload(archive, mode)
    folder = root / OWNER
    for name in FILES:
        require(not present(root / name), 'already exists; refusing overwrite: ' + name)
    notices = {}
    for name, content in data.items():
        if name.startswith('Documentation/'):
            leaf = name.split('/')[-1]
            require(leaf and leaf not in ('.', '..', MARKER) and ':' not in leaf and '\\' not in leaf,
                    'unsafe documentation name')
            require(leaf not in notices, 'duplicate documentation name')
            notices[leaf] = content
    if present(folder):
        ordinary(folder, directory=True)
        # Reuse only an exact subset of upstream notices, never a foreign folder
        # or a previous incomplete deployment with an ownership marker.
        for path in folder.iterdir():
            require(path.name in notices and checksum(path) == digest(notices[path.name]),
                    'foreign or modified notices/ownership record: ' + path.name)
    else:
        folder.mkdir()
    created = []
    try:
        for name, content in notices.items():
            if not present(folder / name):
                exclusive_publish(folder, folder / name, content)
        # The marker authorizes only the three pinned root files, never arbitrary
        # paths from a JSON manifest.
        exclusive_publish(folder, folder / MARKER,
                          (json.dumps(owner_record(), indent=2) + '\n').encode())
        for name in FILES:
            exclusive_publish(folder, root / name, data[name])
            created.append(name)
    except BaseException:
        # Only undo publications made by this call, and only if unchanged.
        # If interrupted/locked, retain the ownership record for explicit recovery.
        for name in reversed(created):
            path = root / name
            if present(path) and checksum(path) == digest(data[name]):
                path.unlink()
        raise
    return status(root)


def select(root, archive, mode):
    data = payload(archive, mode)
    folder = owned(root)
    found = check_files(root)
    if found['alsoft.ini'] != CONFIG[mode]:
        path = root / 'alsoft.ini'
        with tempfile.NamedTemporaryFile(dir=folder, delete=False) as f:
            temp = Path(f.name)
            try:
                f.write(data['alsoft.ini'])
                f.flush()
                os.fsync(f.fileno())
            except BaseException:
                f.close()
                temp.unlink()
                raise
        try:
            require(checksum(path) == found['alsoft.ini'], 'configuration changed during selection')
            os.replace(temp, path)
        finally:
            if present(temp):
                temp.unlink()
    return status(root)


def remove(root):
    folder = owned(root)
    found = check_files(root, allow_missing=True)
    # Remove the loader first. If a later removal fails, the marker remains;
    # rerun remove after closing the game. Never remove changed/foreign files.
    for name in reversed(FILES):
        if name in found:
            path = root / name
            require(checksum(path) == found[name], 'file changed during removal: ' + name)
            path.unlink()
    # Retain upstream notices; deleting the marker ends ownership. Exact notices
    # can be reused on a future install.
    (folder / MARKER).unlink()
    return status(root)


def status(root):
    folder = root / OWNER
    names = [name for name in FILES if present(root / name)]
    if not present(folder / MARKER):
        return {'state': 'foreign-or-unmanaged' if names else 'stock', 'present': names}
    owned(root)
    found = check_files(root, allow_missing=True)
    if len(found) != len(FILES):
        return {'state': 'incomplete', 'present': list(found)}
    mode = next(m for m, sha in CONFIG.items() if sha == found['alsoft.ini'])
    return {'state': 'installed', 'mode': mode, 'release': RELEASE,
            'runtime_validated': False, 'restart_required': True}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=('install', 'select', 'remove', 'status'))
    p.add_argument('game_exe', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--mode', choices=tuple(CONFIG))
    a = p.parse_args()
    try:
        root = game_root(a.game_exe)
        if a.action in ('install', 'select'):
            require(a.archive and a.mode, 'install/select require --archive and --mode')
            result = {'install': install, 'select': select}[a.action](root, a.archive, a.mode)
        else:
            require(not a.archive and not a.mode, 'archive/mode not needed')
            result = {'remove': remove, 'status': status}[a.action](root)
        print(json.dumps(result, indent=2))
    except (OSError, ValueError, KeyError) as e:
        p.exit(1, str(e) + '\n')


if __name__ == '__main__':
    main()
