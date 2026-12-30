"""Deterministic local HLSL include expansion for embedded D3DCompile source."""
import re
from pathlib import Path


def flatten_shader(path, shader_root, stack=()):
    path = Path(path).resolve()
    root = Path(shader_root).resolve()
    if not path.is_relative_to(root):
        raise ValueError(f'shader include outside root: {path}')
    if path in stack:
        raise ValueError(f'cyclic shader include: {path}')
    source = path.read_text(encoding='ascii')
    out = []
    for line in source.splitlines(keepends=True):
        match = re.fullmatch(r'\s*#\s*include\s+"([^"]+)"\s*', line)
        if match:
            child = flatten_shader(path.parent / match[1], root, stack + (path,))
            out.append(child if child.endswith('\n') else child + '\n')
        elif re.match(r'\s*#\s*include\b', line):
            raise ValueError(f'unsupported shader include: {line.strip()}')
        else:
            out.append(line)
    return ''.join(out)
