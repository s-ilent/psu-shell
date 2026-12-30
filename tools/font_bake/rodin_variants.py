"""Explicit visual variants for the pinned Rodin/AOTI profile; never change native keys."""
# native key: (selection method, expected source glyph, expected result glyph)
VARIANTS = {
    0x0025: ('hwid', 'cid00006', 'cid00236'),
    0x007e: ('U+02DC', 'cid00100', 'cid00095'),
    0x2011: ('fwid', 'cid00014', 'cid00662'),
    0x2018: ('fwid', 'cid00098', 'cid00670'),
    0x201c: ('fwid', 'cid00108', 'cid00672'),
    0x223c: ('fwid', 'cid00100', 'cid00665'),
}


def feature_targets(font, tag, source):
    table = font['GSUB'].table
    indices = {i for rec in table.FeatureList.FeatureRecord if rec.FeatureTag == tag
               for i in rec.Feature.LookupListIndex}
    return {sub.mapping[source] for i in indices for sub in table.LookupList.Lookup[i].SubTable
            if source in getattr(sub, 'mapping', {})}


def resolve_variants(font):
    cmap = font.getBestCmap()
    glyphs = font.getGlyphSet()
    result = {}
    for key, (method, source, expected) in VARIANTS.items():
        if cmap.get(key) != source:
            raise ValueError(f'Unexpected source glyph for U+{key:04X}')
        targets = {cmap.get(int(method[2:], 16))} if method.startswith('U+') else feature_targets(font, method, source)
        if targets != {expected} or expected not in glyphs:
            raise ValueError(f'Unexpected {method} target for U+{key:04X}')
        result[key] = expected
    return result
