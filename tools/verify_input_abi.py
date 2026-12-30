"""Compile the production input owner and verify its x86 COM calling conventions."""
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WRAPPERS = (
    ('factory', 20), ('factory_release', 4), ('mouse_create', 16),
    ('keyboard_create', 16), ('joystick_create', 16), ('enum', 20),
    ('mouse_state', 12), ('joystick_state', 12), ('mouse_release', 4),
    ('keyboard_release', 4), ('joystick_release', 4),
)

with tempfile.TemporaryDirectory() as d:
    for variant, defines in (
        ('lean', []),
        ('imgui', ['/DPSU_WITH_IMGUI', '/DPSU_ZIG_CROSS']),
    ):
        obj = Path(d) / (variant + '.obj')
        subprocess.run(
            ['clang-cl', '--target=i686-pc-windows-msvc', '/nologo', '/c',
             '/O2', '/GS-', '/TC', '/Zl', *defines,
             'modules/input_lifecycle.c', f'/Fo{obj}'],
            cwd=ROOT, check=True)
        disassembly = subprocess.check_output(
            ['objdump', '-d', '-Mintel', str(obj)], text=True)
        for name, size in WRAPPERS:
            symbol = f'_hook_input_{name}@{size}'
            m = re.search(r'(?m)^\w+ <' + re.escape(symbol) +
                          r'>:\n(.*?)(?=\n\s*\n|\Z)', disassembly, re.S)
            assert m, (variant, symbol)
            returns = re.findall(r'\bret\b(?:[ \t]+0x([0-9a-f]+))?', m[1])
            assert returns and all(v and int(v, 16) == size for v in returns), (
                variant, name, returns)
            print(f'{variant}: {name}: stdcall stack cleanup {size} bytes '
                  f'({len(returns)} return paths) PASS')
