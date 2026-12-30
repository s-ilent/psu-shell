#!/usr/bin/env python3
"""Capture real build commands and emit separate native MSVC databases.

Zig driver invocations are retained verbatim for subsequent SDK-aware
translation. Do not pass the Zig driver directly to clang-tidy.
"""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BUILDS = {'lean': 'build-cross.sh', 'imgui': 'build-imgui-cross.sh',
          'settings': 'build-settings-cross.sh'}


def capture(root, variant):
    output = subprocess.check_output(
        ['bash', str(root / BUILDS[variant]), '--capture-commands'],
        cwd=root, text=True)
    records = [json.loads(line) for line in output.splitlines() if line.strip()]
    if not records:
        raise ValueError(f'{variant}: no compiler commands captured')
    for record in records:
        if Path(record['directory']).resolve() != root.resolve():
            raise ValueError(f'{variant}: unexpected working directory')
        args = record['arguments']
        if not isinstance(args, list) or not args or not all(isinstance(a, str) for a in args):
            raise ValueError(f'{variant}: invalid command')
    return records


def native_entries(records):
    entries = []
    for record in records:
        args = record['arguments']
        if len(args) > 1 and args[1] == 'c++':
            continue  # Zig requires the pinned SDK and driver translation.
        if '--target=i686-pc-windows-msvc' not in args or '/TC' not in args or '/c' not in args:
            raise ValueError(f'unsupported native compiler invocation: {args!r}')
        sources = [a for a in args[1:] if a.endswith('.c') and not a.startswith(('-', '/'))]
        if len(sources) != 1:
            raise ValueError(f'expected one relative C translation unit: {sources!r}')
        # Drop only the ephemeral output location, not compiler flags.
        normalized = [args[0]]
        i = 1
        while i < len(args):
            arg = args[i]
            if arg.lower() == '/fo':
                if i + 1 >= len(args):
                    raise ValueError('missing /Fo argument')
                i += 2
            elif arg.lower().startswith('/fo'):
                i += 1
            else:
                normalized.append(arg)
                i += 1
        entries.append({'directory': record['directory'],
                        'file': str(Path(record['directory']) / sources[0]),
                        'arguments': normalized})
    return entries


def write_json(path, value):
    # Atomic replacement avoids incomplete databases after interruption.
    with tempfile.NamedTemporaryFile(mode='w', dir=path.parent, delete=False) as stream:
        temp = Path(stream.name)
        try:
            json.dump(value, stream, indent=2)
            stream.write('\n')
        except BaseException:
            temp.unlink(missing_ok=True)
            raise
    try:
        temp.replace(path)
    finally:
        temp.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True,
                        help='directory outside the repository for captured data')
    parser.add_argument('--variant', choices=BUILDS, action='append')
    args = parser.parse_args()
    output = args.output.resolve()
    if output == ROOT or ROOT in output.parents:
        parser.error('output must be outside the source checkout')
    variants = args.variant or list(BUILDS)
    captures = [(variant, capture(ROOT, variant)) for variant in variants]
    # Validate the entire request before publishing any files.
    plans = [(variant, records, native_entries(records)) for variant, records in captures]
    for variant, records, entries in plans:
        expected = set() if variant == 'settings' else {'trace.c', 'modules/controller_direct.c', 'core/config_parse.c', 'core/patch_plan.c', 'modules/input_lifecycle.c'}
        actual = [Path(entry['file']).relative_to(ROOT).as_posix() for entry in entries]
        if not expected.issubset(actual) or (variant == 'settings' and actual) or len(actual) != len(set(actual)):
            raise ValueError(f'{variant}: unexpected native translation units: {actual!r}')
    for variant, records, entries in plans:
        if not entries and (output / variant / 'compile_commands.json').exists():
            raise ValueError(f'{variant}: existing database is not managed by this tool; choose a fresh output directory')
    for variant, records, entries in plans:
        dest = output / variant
        dest.mkdir(parents=True, exist_ok=True)
        write_json(dest / 'build_commands.json', records)
        if entries:
            write_json(dest / 'compile_commands.json', entries)
        print(f'{variant}: {len(records)} captured commands, {len(entries)} MSVC entries; '
              f'{len(records) - len(entries)} Zig commands pending SDK translation')


if __name__ == '__main__':
    main()
