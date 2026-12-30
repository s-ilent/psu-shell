"""Check the shipped cross-linked DLL, not just the standalone C bridge.
This is a PE structural/import/export check, not Windows loader execution.
"""
import hashlib, struct, sys
from inspect_build import PE
p=PE(sys.argv[1]); b=p.data
pe=struct.unpack_from('<I',b,0x3c)[0]; opt=pe+24
assert struct.unpack_from('<H',b,pe+22)[0]&0x2000, 'expected DLL'
def u32(rva):return struct.unpack('<I',p.read(p.base+rva,4))[0]
def string(rva):
    s=bytearray()
    while len(s)<4096:
        c=p.read(p.base+rva+len(s),1)
        if c==b'\0':return s.decode('ascii')
        s+=c
    raise AssertionError('unterminated PE string')
def directory(i):return struct.unpack_from('<II',b,opt+96+i*8)
entry=struct.unpack_from('<I',b,opt+16)[0]; assert p.executable_address(p.base+entry)
exp,size=directory(0); assert exp and size>=40
_,_,_,_,name,base,funcs,names,eat,ent,eot=struct.unpack('<IIHHIIIIIII',p.read(p.base+exp,40))
assert funcs==names==1 and string(name).lower()=='dinput8.dll'
assert string(u32(ent))=='DirectInput8Create'
assert struct.unpack('<H',p.read(p.base+eot,2))[0]==0
export=u32(eat); assert not exp<=export<exp+size and p.executable_address(p.base+export)
assert entry!=export
imp,_=directory(1); assert imp
imports={}
for i in range(256):
    ilt,_,_,name,iat=struct.unpack('<5I',p.read(p.base+imp+i*20,20))
    if not name:break
    dll=string(name).lower(); assert dll not in imports
    symbols=[]
    for j in range(4096):
        v=u32((ilt or iat)+j*4)
        if not v:break
        if v&0x80000000:
            # ws2_32's import library resolves Winsock entry points by ordinal.
            assert dll=='ws2_32.dll', 'unexpected ordinal import'
            symbols.append('#%d'%(v&0xffff))
        else:
            symbols.append(string(v+2))
    else:raise AssertionError('unterminated import thunk')
    imports[dll]=symbols
else:raise AssertionError('unterminated import directory')
assert 'kernel32.dll' in imports and 'user32.dll' in imports
assert {'GetModuleHandleA','QueryPerformanceCounter','QueryPerformanceFrequency','VirtualProtect','LoadLibraryW'}<=set(imports['kernel32.dll'])
for dll in imports:
    assert dll in {'kernel32.dll','user32.dll','shell32.dll','d3d9.dll','imm32.dll','gdi32.dll','msvcrt.dll','ucrtbase.dll','ws2_32.dll'} or dll.startswith('api-ms-win-crt-'), dll
assert directory(5)[0], 'expected base relocations'
for marker in (b'PSU Debug - Engine',b'PSU Debug - Graphics',b'imgui_impl_dx9',b'draw data submitted (pixels unverified)','engine.display.width'.encode()):
    assert marker in b, marker
print(f'PE32 x86 DLL, native entry RVA 0x{entry:X}; single undecorated export DirectInput8Create at RVA 0x{export:X} PASS')
print('Windows system imports only:', ', '.join(imports))
print('DX9 backend and actual panel markers, relocation directory PASS')
print(f'{len(b)} bytes; SHA-256 {hashlib.sha256(b).hexdigest()}')
