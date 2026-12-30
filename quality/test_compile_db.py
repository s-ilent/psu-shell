import json
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import unittest
from compile_db import BUILDS, ROOT, capture, native_entries


class CompileDBTests(unittest.TestCase):
    def test_native_preserves_target_and_defines(self):
        args = ['clang-cl', '--target=i686-pc-windows-msvc', '/c', '/TC', '/O2',
                '/DPSU_WITH_IMGUI', 'trace.c', '/Fo/tmp/with space/trace.obj']
        record = {'directory': '/repo with space', 'arguments': args}
        self.assertEqual(native_entries([record]), [{'directory': '/repo with space',
            'file': '/repo with space/trace.c', 'arguments': args[:-1]}])

    def test_separate_output(self):
        args = ['clang-cl', '--target=i686-pc-windows-msvc', '/c', '/TC', 'trace.c', '/Fo', 'temp.obj']
        self.assertEqual(native_entries([{'directory': '/repo', 'arguments': args}])[0]['arguments'], args[:-2])

    def test_zig_not_mislabeled(self):
        self.assertEqual(native_entries([{'directory': '/repo', 'arguments': ['zig', 'c++', 'settings/app.cpp']}]), [])

    def test_bad_command_fails_closed(self):
        for args in (['cc', 'trace.c'], ['clang-cl', '--target=i686-pc-windows-msvc', '/c', '/TC'],
                     ['clang-cl', '--target=i686-pc-windows-msvc', '/c', '/TC', 'trace.c', 'other.c']):
            with self.subTest(args=args), self.assertRaises(ValueError):
                native_entries([{'directory': '/repo', 'arguments': args}])


    def test_capture_matches_normal_driver_arguments(self):
        # Use a disposable checkout with fake compilers/linkers. The ordinary
        # build path still executes resource preparation, verification and cp.
        with TemporaryDirectory(prefix='psu compile db ') as directory:
            root = Path(directory)
            (root / 'quality').mkdir()
            (root / 'settings').mkdir()
            (root / 'tools').mkdir()
            (root / 'settings/settings.tsv').write_text('fixture\n')
            shutil.copy(ROOT / 'quality/capture_build.sh', root / 'quality')
            # This is a driver-argument mock, not a native install gate fixture.
            (root / 'quality/verify_install_plan.py').write_text('pass\n')
            for script in BUILDS.values():
                shutil.copy(ROOT / script, root)
            for script in ('tools/fix_cross_imports.py', 'tools/verify_imgui_binary.py', 'tools/verify_settings_binary.py'):
                (root / script).write_text('pass\n')
            mock = root / 'mock drivers'
            mock.mkdir()
            log = root / 'calls.jsonl'
            driver = """#!/usr/bin/env python3
import json, os, sys
from pathlib import Path
if sys.argv[1:] == ['version']:
    print('0.15.2')
    sys.exit(0)
name = Path(sys.argv[0]).name
if name != 'lld-link':
    with open(os.environ['MOCK_LOG'], 'a') as stream:
        stream.write(json.dumps(sys.argv[1:]) + '\\n')
for i, arg in enumerate(sys.argv[1:], 1):
    if arg.lower().startswith('/fo'):
        Path(arg[3:]).touch()
    elif arg.lower().startswith('/out:'):
        Path(arg[5:]).touch()
    elif arg == '-o':
        Path(sys.argv[i+1]).touch()
"""
            for name in ('zig', 'clang-cl', 'lld-link'):
                path = mock / name
                path.write_text(driver)
                path.chmod(0o755)
            def normalize(args):
                # mktemp directories legitimately differ per execution.
                import re
                return [re.sub(r'/tmp/tmp\.[A-Za-z0-9]+/', '/TMP/', arg) for arg in args]
            from unittest.mock import patch
            with patch.dict(os.environ, {'PATH': str(mock) + os.pathsep + os.environ['PATH'],
                    'ZIG': str(mock / 'zig'), 'CLANG_CL': str(mock / 'clang-cl'),
                    'MOCK_LOG': str(log), 'TMPDIR': '/tmp'}):
                for variant, script in BUILDS.items():
                    log.unlink(missing_ok=True)
                    before = sorted(str(p.relative_to(root)) for p in root.rglob('*'))
                    records = capture(root, variant)
                    self.assertFalse(log.exists())
                    self.assertEqual(before, sorted(str(p.relative_to(root)) for p in root.rglob('*')))
                    subprocess.run(['bash', str(root / script)], cwd=root, check=True, capture_output=True)
                    called = [json.loads(line) for line in log.read_text().splitlines()]
                    self.assertEqual([normalize(r['arguments'][1:]) for r in records],
                                     [normalize(args) for args in called])


if __name__ == '__main__':
    unittest.main()
