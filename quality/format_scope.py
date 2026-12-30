#!/usr/bin/env python3
"""Inventory tracked source and preview/check only explicitly cleared pilots."""
import argparse
from collections import Counter
import difflib
from pathlib import Path, PurePosixPath
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE_SUFFIXES = {'.c', '.cc', '.cpp', '.h', '.hpp', '.inc', '.hlsl'}
# A preview pilot is not permission to publish a formatting-only migration.
# Expand this list only after the applicable host/native verification gates.
PILOTS = {'modules/geometry_policy.inc': 'c'}


def classify(path):
    p = PurePosixPath(path)
    if p.suffix not in SOURCE_SUFFIXES:
        return None
    if path.startswith(('third_party/', 'settings/imgui/')):
        return 'vendor'
    if path.startswith('graphics/modules/') and p.name.endswith('_source.inc'):
        return 'generated'
    if path.startswith(('profiles/', 'graphics/profiles/')):
        return 'native-profile-hold'
    if p.suffix == '.hlsl':
        return 'shader-hold'
    if path in PILOTS:
        return 'preview-pilot'
    return 'first-party-hold'


def tracked_sources():
    raw = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '-z'])
    paths = [p.decode('utf-8') for p in raw.split(b'\0') if p]
    return [(path, kind) for path in paths if (kind := classify(path))]


def run_formatter(tool, paths, preview):
    # Explicit assumed language for ambiguous .inc fragments; keep original
    # directory for style lookup. Never modify a tracked file here.
    version = subprocess.check_output([tool, '--version'], text=True)
    if 'version 19.1.7' not in version:
        raise SystemExit(f'Expected clang-format 19.1.7, got {version.strip()}')
    changed = 0
    for path in paths:
        if path not in PILOTS:
            raise SystemExit(f'Not a cleared preview pilot: {path}')
        file = ROOT / path
        original = file.read_bytes()
        assumed = file.with_suffix('.' + PILOTS[path])
        formatted = subprocess.check_output(
            [tool, '--style=file', '--fallback-style=none', '--Werror',
             f'--assume-filename={assumed}'], input=original, cwd=ROOT)
        if formatted == original:
            continue
        changed += 1
        if preview:
            diff = difflib.unified_diff(original.decode().splitlines(keepends=True),
                                        formatted.decode().splitlines(keepends=True),
                                        fromfile='a/' + path, tofile='b/' + path)
            sys.stdout.writelines(diff)
        else:
            print(f'Needs formatting: {path}')
    print(f'{len(paths)} preview pilots, {changed} would change; no files written', file=sys.stderr)
    return int(bool(changed) and not preview)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--preview', action='store_true')
    mode.add_argument('--check', action='store_true')
    parser.add_argument('--clang-format', default='clang-format')
    parser.add_argument('paths', nargs='*')
    args = parser.parse_args()
    if args.preview or args.check:
        return run_formatter(args.clang_format, args.paths or list(PILOTS), args.preview)
    if args.paths:
        parser.error('paths require --preview or --check')
    sources = tracked_sources()
    for path, kind in sources:
        print(f'{kind}\t{path}')
    print(dict(sorted(Counter(kind for _, kind in sources).items())), file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
