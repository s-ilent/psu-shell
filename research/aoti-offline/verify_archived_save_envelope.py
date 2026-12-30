"""Check only the storage envelope of the pinned owner-local historical handoff.

No extraction, payload dump, save decoding, modifications or network access.
"""
import argparse
import hashlib
import math
import struct
import zipfile
from collections import Counter
from pathlib import Path

ARCHIVE_SHA256 = 'c589dbf79f54af1dd9586ad0ee4d9a531b09b0786ce4f2fbcda29a7ea69b9049'
BASE = 'psu-modern-src/saves-sandbox/BACKUP/'
SIZE = 156228


def check(path: Path) -> None:
    with path.open('rb') as stream:
        actual = hashlib.file_digest(stream, 'sha256').hexdigest()
    if actual != ARCHIVE_SHA256:
        raise ValueError('unexpected handoff archive identity')
    with zipfile.ZipFile(path) as archive:
        payloads = []
        for name in ('illuminusgame', 'illuminusgame.bak'):
            matches = [info for info in archive.infolist() if info.filename == BASE + name]
            if len(matches) != 1 or matches[0].file_size != SIZE:
                raise ValueError('unexpected save member count or size')
            data = archive.read(matches[0])
            if len(data) != SIZE or struct.unpack_from('<I', data)[0] != SIZE:
                raise ValueError('length envelope mismatch')
            payload = data[4:]
            entropy = -sum((count / len(payload)) * math.log2(count / len(payload))
                           for count in Counter(payload).values())
            print(f'{name}: file={len(data)}, header={SIZE}, payload={len(payload)}, marginal entropy={entropy:.6f}')
            payloads.append(payload)
    equal = sum(a == b for a, b in zip(*payloads))
    if equal != 8:
        raise ValueError('unexpected payload equality count')
    print(f'PASS: both length envelopes match; {equal} equal payload positions, {SIZE - 4 - equal} unequal')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('handoff', type=Path)
    check(parser.parse_args().handoff)
