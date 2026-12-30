"""Narrow declaration selection for legacy host harnesses, not a C parser.

Prefer including real implementation files. Only use these helpers for
fragments which cannot yet be compiled with their native neighbours.
"""
import re


_NON_CODE = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)


def _mask(text):
    return _NON_CODE.sub(lambda m: ''.join('\n' if c == '\n' else ' ' for c in m[0]), text)


def declaration_start(text, prefix):
    """Find a unique line-start declaration prefix, ignoring whitespace/comments."""
    tokens = re.findall(r'\w+|[^\w\s]', prefix)
    pattern = r'^[ \t]*' + r'\s*'.join(re.escape(token) + (r'\b' if token[-1].isalnum() or token[-1] == '_' else '') for token in tokens)
    # Match the first real token, not indentation or masked comment text.
    matches = list(re.finditer(pattern, _mask(text), re.M))
    if len(matches) != 1:
        raise ValueError(f'{prefix}: expected one declaration, found {len(matches)}')
    return matches[0].start() + len(matches[0][0]) - len(matches[0][0].lstrip())


def declaration_range(text, start, end):
    first, last = declaration_start(text, start), declaration_start(text, end)
    if first >= last:
        raise ValueError(f'{start}: reversed declaration range')
    return text[first:last]


def u32_array_declaration(text, name):
    """Select a static const u32 array with a flat initializer or profile macro."""
    first = declaration_start(text, f'static const u32 {name} [] =')
    # The supported initializers contain no statements or nested declarations.
    tail = _mask(text[first:])
    match = re.match(r'static\s+const\s+u32\s+' + re.escape(name) +
                     r'\s*\[\s*\]\s*=\s*(?:\{[^{};]*\}|[A-Za-z_]\w*)\s*;', tail)
    if not match:
        raise ValueError(f'{name}: unsupported array initializer')
    return text[first:first + match.end()]


def host_font_queue(root):
    """Keep the real queue logic, excluding only the native assembly adapter."""
    text = (root / 'modules/font_queue.inc').read_text()
    return (declaration_range(text, 'static const u32 glyph_sites',
                              'static __declspec(naked) void hook_glyph_queue') +
            text[declaration_start(text, 'static __declspec(noinline) void __cdecl identify_glyph'):])
