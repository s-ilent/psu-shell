"""Read-only PE32 inventory and reference signature comparison. Never patches files."""
import argparse, hashlib, json, re, struct
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

class PE:
    def __init__(self,path):
        self.path=Path(path); self.data=self.path.read_bytes(); b=self.data
        if b[:2]!=b'MZ' or len(b)<64: raise ValueError('not an MZ executable')
        p=struct.unpack_from('<I',b,60)[0]
        if b[p:p+4]!=b'PE\0\0': raise ValueError('not a PE executable')
        machine,n,timestamp,_,_,optlen,_=struct.unpack_from('<HHIIIHH',b,p+4)
        if machine!=0x14c or struct.unpack_from('<H',b,p+24)[0]!=0x10b: raise ValueError('expected x86 PE32')
        self.base=struct.unpack_from('<I',b,p+52)[0];self.size=struct.unpack_from('<I',b,p+80)[0];self.timestamp=timestamp
        self.sections=[]
        for i in range(n):
            off=p+24+optlen+40*i
            name,vs,rva,rs,raw=struct.unpack_from('<8s4I',b,off); flags=struct.unpack_from('<I',b,off+36)[0]
            if raw+rs>len(b):raise ValueError('truncated section')
            self.sections.append((name.rstrip(b'\0').decode('ascii','replace'),rva,vs,raw,rs,flags))
    def read(self,va,n):
        for name,rva,vs,raw,rs,flags in self.sections:
            delta=va-self.base-rva
            if 0<=delta and delta+n<=rs:return self.data[raw+delta:raw+delta+n]
        raise ValueError(f'unmapped file address {va:#x}')
    def hits(self,pattern,executable=False):
        hits=[]
        for name,rva,vs,raw,rs,flags in self.sections:
            if executable and not flags&0x20000000:continue
            for m in re.finditer(pattern,self.data[raw:raw+rs]):hits.append(self.base+rva+m.start())
        return hits
    def executable_address(self,va):
        return any(self.base+r<=va<self.base+r+rs and f&0x20000000 for n,r,v,raw,rs,f in self.sections)
    def rtti_vtables(self,name):
        candidates=[]
        for name_va in self.hits(re.compile(re.escape(('.?AV'+name+'@@').encode()))):
            td=name_va-8
            for ptr in self.hits(re.compile(re.escape(struct.pack('<I',td)))):
                col=ptr-12
                try:
                    signature,offset,cd_offset,typ,hierarchy=struct.unpack('<5I',self.read(col,20))
                    if signature!=0 or typ!=td or offset>0x10000 or cd_offset>0x10000:continue
                    hs,ha,nb,arr=struct.unpack('<4I',self.read(hierarchy,16))
                    if hs!=0 or not 1<=nb<=512:continue
                    self.read(arr,4)
                except ValueError:continue
                for loc in self.hits(re.compile(re.escape(struct.pack('<I',col)))):
                    vt=loc+4
                    try: fn=struct.unpack('<I',self.read(vt,4))[0]
                    except ValueError:continue
                    if self.executable_address(fn):candidates.append(dict(vtable=hex(vt),complete_object_locator=hex(col),first_method=hex(fn),subobject_offset=offset))
        return candidates
    def summary(self):
        return dict(file=self.path.name,sha256=hashlib.sha256(self.data).hexdigest(),image_base=hex(self.base),image_size=hex(self.size),timestamp=hex(self.timestamp),sections=[dict(name=n,rva=hex(r),virtual_size=hex(v),file_size=hex(rs),flags=hex(f),sha256=hashlib.sha256(self.data[raw:raw+rs]).hexdigest()) for n,r,v,raw,rs,f in self.sections])

FUNCTIONS=['SCREEN_SIZE_GETTER','SCREEN_SIZE_WRAPPER','SAFE_AREA_OFFSET','CSD_SET_CANVAS','CSD_UPDATE','CSD_DRAW_PROJECT','DRAW_2D_VERTICES','TEXT_WRAPPER','TEXT_LAYOUT','FONT_ENQUEUE','ICON_ENQUEUE','CSD_FIND_ELEMENT','BUBBLE_DRAW_FUNCTION']
CLASSES=['TWindowCore','TWindowCSD','TWindowScreen','TSaveWindow','TWindowTitle','TFukidasiBase','TFukidasiNormal','TQuestUnitTelop','TRadarMap','TRadarMapCompass','TRadarMapFrame','TRadarMapMaskDisplayer']

def compare(target,reference):
    vals={k:int(v,16) for k,v in re.findall(r'^#define PSU_(\w+) (0x[0-9a-fA-F]+)$',(ROOT/'profiles/aoti_offline.h').read_text(),re.M)}
    if reference.base!=vals['IMAGE_BASE'] or reference.size!=vals['IMAGE_SIZE']:raise ValueError('reference must be the known offline AOTI image')
    report=target.summary();report['reference']=reference.summary()['sha256'];report['function_candidates']={}
    for key in FUNCTIONS:
        va=vals[key]; raw=reference.read(va,32)
        # Exact bytes only, except two proven absolute operands in the getter.
        # Relocated call/operand changes can prevent matches; zero is inconclusive.
        if key=='SCREEN_SIZE_GETTER':pattern=re.escape(raw[:8])+b'.{4}'+re.escape(raw[12:16])+b'.{4}'+re.escape(raw[20:25]);mask='two absolute globals masked'
        else:pattern=re.escape(raw);mask='32 exact bytes'
        hits=target.hits(re.compile(pattern,re.S),True)
        report['function_candidates'][key]=dict(reference=hex(va),pattern=mask,matches=[hex(x) for x in hits])
    report['rtti_name_candidates']={name:[hex(x) for x in target.hits(re.compile(re.escape(('.?AV'+name+'@@').encode())))] for name in CLASSES}
    report['rtti_vtable_candidates']={name:target.rtti_vtables(name) for name in CLASSES}
    report['warning']='Candidate addresses only. No compatibility claim; verify ABI, stack layouts, callers, vtables and object offsets independently.'
    return report

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('--reference',type=Path);p.add_argument('--output',type=Path);a=p.parse_args()
    pe=PE(a.exe); report=compare(pe,PE(a.reference)) if a.reference else pe.summary()
    result=json.dumps(report,indent=2)+'\n'
    if a.output:a.output.write_text(result)
    else:print(result,end='')
if __name__=='__main__':main()
