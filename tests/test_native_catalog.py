"""The research catalog retains typed topology separately from patch claims."""
import _repo  # Shared tool import paths
from export_native_catalog import export, ROOT


def main():
    data = export(ROOT)
    assert data == export(ROOT), 'non-deterministic export'
    tables = data['native_topology']
    assert len(tables) == 13
    for path, rows in tables.items():
        assert data['counts']['native_topology_rows'][path] == len(rows)
        assert path in data['source_sha256']
    # Both original direct edges and RTTI-backed slots are separately indexed.
    refs = data['address_index']['0x005672A0']
    assert any(r['category'] == 'native_topology' and r['field'] == 'target' for r in refs)
    for va, refs in data['address_index'].items():
        for r in refs:
            if r['category'] == 'native_topology':
                assert r['field'] != 'offset', 'object-relative offset treated as VA'
                raw = tables[r['source']][r['row']][r['field']]
                assert int(raw, 16) == int(va, 16)
    print('13 native topology tables, deterministic export and typed address references PASS')


if __name__ == '__main__':
    main()
