"""Compile the shared x86 TU and inspect Track B trampolines.
--object permits inspection of an already compiled object (including a
focused harness); neither mode executes the game."""
import re, struct, subprocess, sys, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def verify(obj):
    # GNU objdump can incorrectly apply a global COFF label to every COMDAT
    # section with the same section-relative address. Decode each function's
    # own raw bytes; these checks intentionally ignore relocation addresses.
    data=Path(obj).read_bytes()
    machine,sections,_,symbols,count,optional,_=struct.unpack_from('<HHIIIHH',data)
    assert machine==0x14c and optional==0 and symbols+18*count+4<=len(data)
    strings=symbols+18*count
    string_size=struct.unpack_from('<I',data,strings)[0]
    assert 4<=string_size<=len(data)-strings
    functions={}
    i=0
    while i<count:
        pos=symbols+18*i
        raw=data[pos:pos+8]
        value,section,kind,storage,aux=struct.unpack_from('<IhHBB',data,pos+8)
        if raw[:4]==b'\0'*4:
            offset=struct.unpack_from('<I',raw,4)[0]
            assert 4<=offset<string_size
            name=data[strings+offset:strings+string_size].split(b'\0',1)[0]
        else:
            name=raw.split(b'\0',1)[0]
        if kind==0x20 and 1<=section<=sections:
            functions.setdefault(name.decode('ascii'),[]).append((section,value))
        i+=1+aux
    def block(name):
        entries=functions.get('_'+name,[])
        assert len(entries)==1,(name,entries)
        section,value=entries[0]
        sh=20+40*(section-1)
        size,offset=struct.unpack_from('<II',data,sh+16)
        # The compiled naked adapters each occupy their own COMDAT. Fail
        # rather than accidentally inspecting adjacent functions if that changes.
        assert value==0 and size>0 and offset+size<=len(data),(name,size,value)
        assert sum(s==section for refs in functions.values() for s,_ in refs)==1,name
        with tempfile.TemporaryDirectory() as d:
            raw=Path(d)/'function.bin';raw.write_bytes(data[offset:offset+size])
            disassembly=subprocess.check_output(['objdump','-D','-b','binary','-m','i386','-Mintel',str(raw)],text=True)
        return [l.split('\t')[-1].strip() for l in disassembly.splitlines() if re.match(r'^\s*[0-9a-f]+:\s',l) and '\t' in l]
    def preserving(name,n=1,gated=False):
        b=block(name)
        for ins in ('pushf','pusha','fxsave','cld','fxrstor','popa','popf'):
            assert sum(x.split()[0]==ins for x in b)==n+(1 if gated and ins=='pushf' else 2 if gated and ins=='popf' else 0),(name,ins,b)
        assert sum(x.startswith('add    esp,0x8') for x in b)==n,(name,b)
        return b
    for name in ('frame','motion_work','motion_node','motion_alt'):
        b=preserving('hook_highfps_'+name)
        assert b[-1].startswith('jmp') and not any(x.startswith('ret') for x in b),name
    for name in ('camera','draw_b','font','lod_pose','model_palette_a','model_palette_b','model_rigid_a','model_rigid_b'):
        b=preserving('hook_highfps_'+name,1,True)
        assert [x.split()[0] for x in b[:6]]==['pushf','cmp','jne','popf','jmp','popf'],name
        assert sum(x.startswith('jmp') for x in b)==2 and sum(x.startswith('call') for x in b)==1,name
        assert b[-1].startswith('jmp') and not any(x.startswith('ret') for x in b),name
    draw=preserving('hook_highfps_draw_a',2)
    assert sum(x.startswith('call') for x in draw)==3 and draw[-1]=='ret'
    view=preserving('hook_highfps_view_set')
    assert re.search(r'mov\s+eax,DWORD PTR \[esp\+0x4\]',view[-3])
    assert view[-2]=='push   eax' or re.fullmatch(r'push\s+eax',view[-2])
    assert view[-1].startswith('jmp') and not any(x.startswith('ret') for x in view)
    proj=preserving('hook_highfps_proj_set')
    assert re.search(r'mov\s+eax,ds:0xd6d9e0',proj[-2]) and proj[-1].startswith('jmp')
    for name in ('motion_eval','motion_build','motion_palette'):
        b=preserving('hook_highfps_'+name,2,True)
        assert sum(x.startswith('call') for x in b)==3 and b[-1]=='ret',name
        assert sum(re.search(r'push\s+DWORD PTR \[esp\+0x10\]',x)!=None for x in b)==4,name
        assert any(re.search(r'lea\s+esp,\[esp\+0x10\]',x) for x in b),name
    actor=preserving('hook_highfps_lod_actor',2,True)
    assert sum(x.startswith('call') for x in actor)==3 and actor[-1].startswith('ret') and '0x10' in actor[-1]
    assert sum(re.search(r'push\s+DWORD PTR \[esp\+0x10\]',x)!=None for x in actor)==4
    assert sum(x.startswith('jmp') for x in actor)==1
    for name in ('material','particle_vertices'):
        b=preserving('hook_highfps_'+name,1,True)
        assert sum(x.startswith('call') for x in b)==1
        assert sum(x.startswith('jmp') for x in b)==2 and b[-1].startswith('jmp')
        assert not any(x.startswith('ret') for x in b)
    material=block('hook_highfps_material')
    assert [x.split()[0] for x in material[:8]]==['pushf','cmp','je','cmp','jne','popf','jmp','popf']
    particle=preserving('hook_highfps_particle',2,True)
    assert sum(x.startswith('call') for x in particle)==3 and particle[-1].startswith('ret') and '0x8' in particle[-1]
    assert sum(re.search(r'push\s+DWORD PTR \[esp\+0x8\]',x)!=None for x in particle)==2
    assert sum(x.startswith('jmp') for x in particle)==1
    update=preserving('hook_highfps_particle_update',2,True)
    assert sum(x.startswith('call') for x in update)==3 and update[-1].startswith('ret') and '0x4' in update[-1]
    assert sum(re.search(r'push\s+DWORD PTR \[esp\+0x4\]',x)!=None for x in update)==1
    assert sum(x.startswith('jmp') for x in update)==1
    material_eval=preserving('hook_highfps_material_eval',1,True)
    assert [x.split()[0] for x in material_eval[:8]]==['pushf','cmp','je','cmp','jne','popf','jmp','popf']
    assert sum(x.startswith('call') for x in material_eval)==2 and material_eval[-1]=='ret'
    assert sum(re.search(r'push\s+DWORD PTR \[esp\+0x10\]',x)!=None for x in material_eval)==4
    assert any(re.search(r'lea\s+esp,\[esp\+0x10\]',x) for x in material_eval)
    assert sum(x.startswith('jmp') for x in material_eval)==1
    group=preserving('hook_highfps_group',1,True)
    assert [x.split()[0] for x in group[:9]]==['pushf','cmp','jne','popf','cmp','jge','jmp','jmp','popf']
    assert sum(bool(re.search(r'cmp\s+edi,0x40',x)) for x in group)==2
    assert sum(x.startswith('jge') for x in group)==2
    assert sum(x.startswith('jmp') for x in group)==4
    assert sum(x.startswith('call') for x in group)==1 and not any(x.startswith('ret') for x in group)
    lock=block('hook_highfps_lock')
    assert any(re.search(r'test\s+eax,eax',x) for x in lock)
    assert any(x.startswith('js ') for x in lock)
    assert any(re.search(r'mov\s+eax,ds:0xd6f7c8',x) for x in lock)
    assert sum(x=='popf' for x in lock)==2
    assert sum(x.startswith('jmp') for x in lock)==2
    fail=preserving('b_lock_fail')
    assert any(re.search(r'mov\s+eax,ds:0xd6f7c8',x) for x in fail)
    assert fail[-1].startswith('jmp')
    pace=preserving('hook_highfps_pace_scope',2)
    assert sum(x.startswith('call') for x in pace)==3 and pace[-1]=='ret'
    assert preserving('b_replay_preserved')[-1]=='ret'
    camera=block('b_submit_camera')
    assert re.search(r'push\s+esi',camera[0])
    assert re.search(r'mov\s+esi,DWORD PTR \[esp\+0x8\]',camera[1])
    assert any(re.search(r'pop\s+esi',x) for x in camera) and camera[-1]=='ret'
    for name,argc,gated in (('csd_eval',6,True),('csd_channel',4,True),('csd_cast',7,True),('csd_draw',4,True)):
        b=preserving('hook_highfps_'+name,2,gated)
        assert sum(x.startswith('call') for x in b)==3 and b[-1]=='ret',name
        assert sum(x.startswith('jmp') for x in b)==1 and next(i for i,x in enumerate(b) if x.startswith('jmp'))<next(i for i,x in enumerate(b) if x.startswith('fxsave')),name
        off=hex(argc*4)
        assert sum(re.search(r'push\s+DWORD PTR \[esp\+'+off+r'\]',x)!=None for x in b)==argc,name
        assert any(re.search(r'lea\s+esp,\[esp\+'+off+r'\]',x) for x in b),name
    join=preserving('hook_highfps_csd_join',1,True)
    assert sum(re.search(r'mov\s+eax,DWORD PTR \[esi\+0xbc\]',x)!=None for x in join)==2
    assert sum(x.startswith('jmp') for x in join)==2
    assert re.search(r'mov\s+eax,DWORD PTR \[esi\+0xbc\]',join[-2]) and join[-1].startswith('jmp')
    for name,slot in (('textured','0x14'),('plain','0x20'),('multi','0x14'),('compact','0x20')):
        b=preserving('hook_highfps_csd_'+name,1,True)
        assert sum(x.startswith('call') for x in b)==3,name
        assert sum(re.search(r'call\s+DWORD PTR \[edx\+'+slot+r'\]',x)!=None for x in b)==2,name
        assert sum(re.fullmatch(r'push\s+ecx',x)!=None for x in b)==2,name
        assert sum(re.fullmatch(r'mov\s+ecx,eax',x)!=None for x in b)==2,name
        assert sum(x.startswith('jmp') for x in b)==2 and b[-1].startswith('jmp'),name
    anchor=preserving('hook_highfps_csd_anchor',2,True)
    assert sum(x.startswith('call') for x in anchor)==3 and anchor[-1].startswith('ret') and '0x4' in anchor[-1]
    assert sum(re.search(r'push\s+DWORD PTR \[esp\+0x4\]',x)!=None for x in anchor)==1
    assert sum(x.startswith('jmp') for x in anchor)==1 and next(i for i,x in enumerate(anchor) if x.startswith('jmp'))<next(i for i,x in enumerate(anchor) if x.startswith('fxsave'))
    print('40 Track B x86 trampoline preservation/branch/cleanup checks PASS')
if len(sys.argv)==3 and sys.argv[1]=='--object':
    verify(Path(sys.argv[2]))
else:
    assert len(sys.argv)==1,'usage: tools/verify_highfps_abi.py [--object path]'
    with tempfile.TemporaryDirectory() as d:
        obj=Path(d)/'trace.obj'
        subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/O2','/GS-','/TC','/Zl','/DEXPERIMENT=13','/DWORLD_LABELS=1','/DWORLD_REFINEMENT=1','/DWORLD_DIALOGUE=1','/DRADAR_REFINEMENT=1','trace.c',f'/Fo{obj}'],cwd=ROOT,check=True)
        verify(obj)
