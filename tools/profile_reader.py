"""Read flat literal native-profile tables for verification, not general C."""
import re


def literal_defines(text):
    """Preserve values while tolerating aligned and continued object macros."""
    text = re.sub(r'\\\r?\n', '', text)
    return dict(re.findall(
        r'^[ \t]*#[ \t]*define[ \t]+(PSU_\w+)[ \t]+(0x[0-9a-fA-F]+|\{[^}]+\})[ \t]*\r?$',
        text, re.M))


def hex_array(text, name):
    """Require one flat initializer; reject unresolved or unexpected tokens."""
    pattern = rf'\b{re.escape(name)}\s*\[\s*\]\s*=\s*\{{([^}}]*)\}}\s*;'
    matches = re.findall(pattern, text)
    if len(matches) != 1:
        raise ValueError(f'{name}: expected exactly one initializer')
    parts = matches[0].strip().split(',')
    if not parts[-1].strip():
        parts.pop()
    if not parts or any(not re.fullmatch(r'0[xX][0-9a-fA-F]+', p.strip()) for p in parts):
        raise ValueError(f'{name}: expected comma-separated hexadecimal literals')
    return [int(p.strip(), 16) for p in parts]


def macro_rows(text, name, fields):
    """Parse a comment-only/flat X-macro table, consuming every row.

    Fields preceding the byte sequence are address, identifier or decimal.
    This deliberately rejects arbitrary C expressions and directives.
    """
    text = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/', ' ', text)
    pattern = re.compile(rf'\s*{re.escape(name)}\s*\(([^()]*)\)')
    patterns = {'address': r'0[xX][0-9a-fA-F]+[uU]',
                'identifier': r'[A-Za-z_]\w*', 'decimal': r'[0-9]+'}
    rows = []
    pos = 0
    while text[pos:].strip():
        match = pattern.match(text, pos)
        if match is None:
            raise ValueError(f'{name}: unexpected table content at offset {pos}')
        parts = [part.strip() for part in match[1].split(',')]
        if len(parts) <= len(fields):
            raise ValueError(f'{name}: missing signature bytes')
        values = []
        for part, kind in zip(parts, fields):
            if not re.fullmatch(patterns[kind], part):
                raise ValueError(f'{name}: invalid {kind}: {part!r}')
            values.append(part if kind == 'identifier' else
                          int(part[:-1], 16) if kind == 'address' else int(part, 10))
        signature = parts[len(fields):]
        if any(not re.fullmatch(r'0[xX][0-9a-fA-F]+', part) for part in signature):
            raise ValueError(f'{name}: invalid signature byte token')
        rows.append((*values, bytes(int(part, 16) for part in signature)))
        pos = match.end()
    return rows


def signature_spans(text, prefix, expected_count):
    """Require paired literal SITE/SIG defines and the expected inventory size."""
    defines = literal_defines(text)
    sites = {name[:-5]: value for name, value in defines.items()
             if name.startswith(prefix) and name.endswith('_SITE')}
    signatures = {name[:-4]: value for name, value in defines.items()
                  if name.startswith(prefix) and name.endswith('_SIG')}
    if sites.keys() != signatures.keys() or len(sites) != expected_count:
        raise ValueError(f'{prefix}: incomplete signature inventory')
    return [(int(sites[name], 16), bytes(hex_array('signature[]=' + value + ';', 'signature')))
            for name, value in signatures.items()]
