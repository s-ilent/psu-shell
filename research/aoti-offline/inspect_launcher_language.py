#!/usr/bin/env python3
"""Read-only metadata census of the two recovered PSU launcher Lang*.bin archives.

This is an observed-layout verifier, not a general BIN decoder. It emits names,
structural metadata and hashes; never emits the original bitmap or string data.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def align16(n):
    return (n + 15) & ~15


def text_metadata(data):
    require(len(data) >= 0x40, 'short text member')
    size, directory = struct.unpack_from('<2I', data)
    require(size == len(data) and directory == 8, 'unexpected text header')
    first, = struct.unpack_from('<I', data, directory)
    require(directory < first <= size - 4 and (first - directory) % 4 == 0,
            'invalid group directory')
    groups = list(struct.unpack_from(f'<{(first-directory)//4}I', data, directory))
    strings_start, = struct.unpack_from('<I', data, first)
    require(first < strings_start < size and (strings_start-first) % 4 == 0,
            'invalid string table')
    boundaries = groups + [strings_start]
    require(all(first <= a < b <= strings_start and (b-a) % 4 == 0
                for a, b in zip(boundaries, boundaries[1:])), 'invalid group boundaries')
    offsets = list(struct.unpack_from(f'<{(strings_start-first)//4}I', data, first))
    require(offsets[0] == strings_start and all(strings_start <= a < b <= size
                and a % 2 == b % 2 == 0 for a, b in zip(offsets, offsets[1:]+[size])),
            'invalid text offsets')
    lengths = []
    for a, b in zip(offsets, offsets[1:]+[size]):
        require(b-a >= 2 and data[b-2:b] == b'\0\0', 'missing string terminator')
        payload = data[a:b-2]
        require(all(payload[i:i+2] != b'\0\0' for i in range(0,len(payload),2)),
                'interior terminator or padding')
        payload.decode('utf-16-le', 'strict')
        lengths.append(len(payload)//2)
    return {'size': size, 'group_directory_offset': directory,
            'group_offsets': groups, 'group_counts': [(b-a)//4 for a,b in zip(boundaries,boundaries[1:])],
            'string_data_offset': strings_start, 'string_count': len(offsets),
            'empty_strings': lengths.count(0), 'utf16_code_units': sum(lengths),
            'max_string_code_units': max(lengths)}


def inspect(data):
    require(len(data) >= 32, 'short archive header')
    version, count, index_bytes, table, names, word5, word6, word7 = struct.unpack_from('<8I',data)
    require(version == 1 and 0 < count <= 4096 and table == 32 and
            names == table + count*16 and (word5,word6,word7)==(16,16,0),
            'unexpected observed archive header')
    index_end = table + index_bytes
    require(names < index_end <= len(data) and align16(index_end) <= len(data), 'invalid name area')
    require(not any(data[index_end:align16(index_end)]), 'nonzero index padding')
    entries=[]; next_name=names; next_payload=align16(index_end); seen=set()
    for i in range(count):
        flags,size,offset,name_offset = struct.unpack_from('<4I',data,table+i*16)
        require(flags == 0 and size > 0 and offset == next_payload and
                offset + size <= len(data) and align16(offset+size) <= len(data), 'invalid member range')
        require(name_offset == next_name and names <= name_offset < index_end, 'invalid name pointer')
        end=data.find(b'\0',name_offset,index_end)
        require(end > name_offset, 'unterminated member name')
        name=data[name_offset:end].decode('ascii','strict')
        require(name not in seen, 'duplicate name'); seen.add(name); next_name=end+1
        payload=data[offset:offset+size]
        row={'index':i,'name':name,'offset':offset,'size':size,'sha256':sha(payload)}
        if name.endswith('.bmp'):
            require(len(payload)>=54,'short BMP')
            magic,file_size,_,_,pixels,dib,width,height,planes,bpp=struct.unpack_from('<2sIHHIIiiHH',payload)
            require(magic==b'BM' and file_size==size and dib==40 and planes==1 and bpp==8 and
                    width>0 and height>0 and 54<=pixels<size and
                    pixels+((width+3)&~3)*height==size,'unexpected BMP header or extent')
            row.update(width=width,height=height,bpp=bpp,pixel_offset=pixels)
        elif name=='text.bin':
            row['text']=text_metadata(payload)
        else:
            raise ValueError('unsupported member type')
        next_payload=align16(offset+size)
        require(not any(data[offset+size:next_payload]),'nonzero member padding')
        entries.append(row)
    require(next_name==index_end and next_payload==len(data),'trailing bytes or names')
    require(sum('text' in row for row in entries)==1,'expected one text member')
    return {'sha256':sha(data),'bytes':len(data),'header_words':[version,count,index_bytes,table,names,word5,word6,word7], 'members':entries}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archives',type=Path,nargs='+')
    args=parser.parse_args()
    print(json.dumps({p.name:inspect(p.read_bytes()) for p in args.archives},indent=2))
