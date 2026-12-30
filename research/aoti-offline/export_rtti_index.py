#!/usr/bin/env python3
"""Export a searchable TSV from the pinned AOTI offline RTTI census."""
import argparse
import csv
import json
from pathlib import Path

EXPECTED_SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
FIELDS = ('decorated_type', 'vtable_va', 'first_method_va', 'locator_va',
          'hierarchy_descriptor_va', 'type_descriptor_va', 'subobject_offset_dec',
          'constructor_displacement_offset_dec', 'hierarchy_attributes_dec',
          'task_base_offsets_dec')


def export(source, output):
    census = json.loads(source.read_text(encoding='utf-8'))
    if (census.get('schema_version'), census.get('reference_sha256'),
            census.get('address_kind'), census.get('image_base')) != (
            1, EXPECTED_SHA, 'preferred-image VA', 0x400000):
        raise ValueError('expected pinned AOTI offline RTTI census schema 1')
    tables = sorted(census['vtable_candidates'], key=lambda row: row['vtable'])
    if len({row['vtable'] for row in tables}) != len(tables):
        raise ValueError('duplicate vtable address')
    with output.open('w', encoding='utf-8', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(FIELDS)
        for row in tables:
            addresses = (f'0x{row[k]:08X}' for k in (
                'vtable', 'first_method', 'locator', 'hierarchy_descriptor',
                'type_descriptor'))
            task_offsets = ','.join(str(base['mdisp']) for base in row['bases']
                                    if base['name'] == '.?AVTTask@@')
            writer.writerow((row['name'], *addresses, row['subobject_offset'],
                             row['constructor_displacement_offset'],
                             row['hierarchy_attributes'], task_offsets))
    return len(tables)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    print(f'{export(args.source, args.output)} vtable rows')
