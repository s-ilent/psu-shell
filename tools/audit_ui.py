#!/usr/bin/env python3
"""Read-only static caller census + runtime rendering coverage. Python 3, optional GNU objdump."""
import argparse, csv, math, re, struct, subprocess, json, collections
from pathlib import Path
from inspect_build import PE
from source_view import source, ROOT

def bits(s):
    return tuple(struct.unpack('<f',struct.pack('<I',int(x,16)))[0] for x in s.split(','))
def hx(v): return f'0x{v:08X}'
def fields(line): return dict(re.findall(r'(\w+)=([^\s]+)',line))
TARGETS={'screen':0x761150,'secondary':0x753bd0,'offset':0x5645c0,'root':0x784170,'raw':0x71d160,'glyph':0x4b6f10,'wrapper':0x5672a0,'layout':0x4b8090,'layout_alt':0x4b87c0,'layout_byte':0x4b8bc0,'csd_update':0x493660,'icon_enqueue':0x5c0b60}

def static_scan(pe, lines):
    targets={v:k for k,v in TARGETS.items()}; found=collections.defaultdict(set)
    for line in lines:
        if 'call' not in line: continue
        m=re.match(r'\s*([0-9a-f]+):\s+e8\s+(?:[0-9a-f]{2}\s+){4}\s*call\s+0x([0-9a-f]+)\b',line,re.I)
        if not m: continue
        a,b=map(lambda x:int(x,16),m.groups())
        if b not in targets or not pe.executable_address(a):continue
        try:d=pe.read(a,5)
        except ValueError:continue
        if d[0]==0xe8 and a+5+struct.unpack_from('<i',d,1)[0]==b:found[targets[b]].add(a)
    src=source(); rows=[]
    for k in TARGETS:
        n='wrapper_returns' if k=='wrapper' else k+'_sites'
        m=re.search(r'\b'+n+r'\[\]=\{(.*?)\};',src,re.S)
        listed={int(x,16)-(5 if k=='wrapper' else 0) for x in re.findall(r'0x[0-9a-fA-F]+',m[1])} if m else set()
        if k=='raw':
            m=re.search(r'^#define PSU_CSD_VERTEX_SITE (0x[0-9a-fA-F]+)$',(ROOT/'profiles/aoti_offline.h').read_text(),re.M)
            if m:listed.add(int(m[1],16))
        for a in sorted(found[k]|listed):rows.append(dict(family=k,call=hx(a),return_address=hx(a+5),decoded_call=a in found[k],listed_in_patch=a in listed,meaning='provenance only' if k=='wrapper' else 'instrumentation inventory, not a fix'))
    return rows

def strip_area(line):
    if line.startswith('['):
        end=line.find('] ')
        if end>1:return line[end+2:]
    return line

def parse_runs(path):
    runs=[];run=None
    for i,line in enumerate(path.read_text(encoding='utf-8-sig',errors='replace').splitlines(),1):
        raw=line;line=strip_area(line)
        if line.startswith('PSU UI trace'):
            run={'header':raw,'resolution':None,'rows':[],'arrow':[],'source':path.name};runs.append(run);continue
        if run is None:continue
        d=fields(line)
        if line.startswith('screen call=') and d.get('size'):
            size=tuple(map(int,d['size'].split('x')))
            if run['resolution'] is not None and run['resolution']!=size:run['mixed_resolution']=True
            run['resolution']=size
        if line.startswith('dialogue arrow '):run['arrow'].append((i,d))
        kind=next((k for k in ('CSD vertices','font glyph','raw vertices') if line.startswith(k+' ')),None)
        if kind is None or 'bounds_bits' not in d or 'site' not in d:continue
        # Raw font draws duplicate the dedicated glyph samples.
        if kind=='raw vertices' and d['site'] in ('0x004B73DA','0x004B75E5'):continue
        try:b=bits(d['bounds_bits']);out=bits(d.get('output_bits',d['bounds_bits']))
        except (ValueError,struct.error):continue
        if len(b)!=4 or len(out)!=4 or not all(math.isfinite(x) for x in b+out) or d.get('finite')=='0':continue
        key=(kind,d['site'],d.get('update_return',''),d.get('flags',''),d.get('origin_return',''),d.get('outer_return',''),d.get('primitive',''),d.get('format',''))
        run['rows'].append((key,i,b,out,d))
    return runs

def dimensions(b):return (b[2]-b[0],b[3]-b[1])
def report_run(run, ref=None):
    w,h=run['resolution'] or (0,0);g=collections.defaultdict(list);native=collections.defaultdict(list)
    for row in run['rows']:g[row[0]].append(row)
    if ref:
        for row in ref['rows']:native[row[0]].append(row)
    rows=[]
    for k,items in g.items():
        un=[r for r in items if r[4].get('scaled')=='0']; scaled=[r for r in items if r[4].get('scaled')=='1']; candidates=[]; off=[]
        for r in un:
            x,y,xx,yy=r[2];a,b=dimensions(r[2]); visible=w and h and xx>0 and yy>0 and x<w and y<h
            # Size heuristic only; fullscreen layer fragments, masks and intentional effects can be small.
            if visible and 0<a<=w*.35 and 0<b<=h*.25 and (k[0]=='font glyph' or k[3] not in ('0x00000018',)):candidates.append(r)
        for r in scaled:
            x,y,xx,yy=r[3]
            if w and h and (xx<=0 or yy<=0 or x>=w or y>=h):off.append(r)
        exact=0;refscaled=0
        if ref and not run.get('mixed_resolution') and not ref.get('mixed_resolution') and ref['resolution']:
            rw,rh=ref['resolution'];sx,sy=w/rw,h/rh
            def near(a,b):return all(abs(x-y)<.5 for x,y in zip(a,b))
            for r in un:
                a,b=dimensions(r[2]); matches=[dimensions(n[2]) for n in native[k]]
                if a>0 and b>0 and any(near((a,b),m) for m in matches):exact+=1
                if a>0 and b>0 and any(near((a,b),(m[0]*sx,m[1]*sy)) for m in matches):refscaled+=1
        status='review: unscaled glyphs' if k[0]=='font glyph' and candidates else 'review: small unscaled geometry' if candidates else 'unscaled / may be intentional' if un else 'transformed samples only'
        if scaled and un:status='mixed outcomes; '+status
        if off:status+='; transformed off-screen sample'
        rows.append(dict(zip(('kind','site','update','flags','origin','outer','primitive','format'),k),samples=len(items),scaled=len(scaled),unscaled=len(un),small_visible_unscaled=len(candidates),transformed_offscreen=len(off),native_same_extent_candidates=exact,native_scaled_extent_candidates=refscaled,first_line=items[0][1],example_line=(candidates or un or items)[0][1],example_bounds=str(tuple(round(x,2) for x in (candidates or un or items)[0][2])),status=status))
    return sorted(rows,key=lambda r:(-int(r['small_visible_unscaled']>0),-r['native_same_extent_candidates'],-r['small_visible_unscaled'],r['site'],r['origin']))
def write_csv(path, rows):
    if not rows:path.write_text('',encoding='utf-8');return
    with path.open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=rows[0].keys());writer.writeheader();writer.writerows(rows)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('logs',nargs='+',type=Path);p.add_argument('--exe',type=Path);p.add_argument('--disassembly',type=Path,help='existing GNU objdump -d -Mintel output; otherwise invoke objdump');p.add_argument('--objdump',default='objdump');p.add_argument('--out',type=Path,default=Path('ui-audit'));a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
    runs=[r for l in a.logs for r in parse_runs(l)];refs=[r for r in runs if r['resolution']==(1280,720) and 'native-control' in r['header'] and not r.get('mixed_resolution')];ref=refs[-1] if refs else None;summary=[]
    for i,r in enumerate(runs,1):
        rows=report_run(r,ref if r is not ref and r['resolution'] and r['resolution'][0]>1280 else None);write_csv(a.out/f'run-{i:02d}.csv',rows)
        summary.append(dict(run=i,header=r['header'],source=r['source'],resolution=r['resolution'],mixed_resolution=r.get('mixed_resolution',False),samples=len(r['rows']),groups=len(rows),groups_with_small_unscaled=sum(x['small_visible_unscaled']>0 for x in rows),groups_with_unscaled_glyphs=sum(x['kind']=='font glyph' and x['small_visible_unscaled']>0 for x in rows),arrow_modes=dict(collections.Counter(d.get('anchor_mode','?') for _,d in r['arrow']))))
    result={'runs':summary,'warning':'Sampled logs, not exhaustive gameplay or visual verification. Size matches are candidates, not paired draws. Static linear disassembly misses indirect calls and can decode embedded data. No executable writes.'}
    if a.exe:
        pe=PE(a.exe);
        # The static targets are from the offline AOTI profile, not portable guesses.
        if pe.base!=0x400000 or pe.size!=0xab0000 or pe.read(0x59f484,5)!=bytes.fromhex('e8 17 7e fc ff') or pe.read(0x5fc141,5)!=bytes.fromhex('e8 4a bf eb ff'):p.error('static addresses require the known offline AOTI executable; use tools/inspect_build.py for other versions')
        result['exe']=pe.summary();result['rtti_names']=sorted({m.decode('ascii') for m in re.findall(rb'\.\?AV([A-Za-z_][A-Za-z_0-9]*)@@\x00',pe.data) if re.search(rb'Window|Radar|Fukidasi|Telop|NextPage|Dialog|Caption|Font|Message|Map|Menu',m,re.I)})
        if a.disassembly:
            with a.disassembly.open(errors='replace') as f:static=static_scan(pe,f)
        else:
            proc=subprocess.Popen([a.objdump,'-d','-Mintel',str(a.exe)],stdout=subprocess.PIPE,text=True,errors='replace');static=static_scan(pe,proc.stdout);assert proc.wait()==0,'objdump failed'
        vtables={n:pe.rtti_vtables(n) for n in result['rtti_names']};(a.out/'rtti-vtables.json').write_text(json.dumps(vtables,indent=2)+'\n');result['rtti_classes_with_vtable_candidates']=sum(bool(v) for v in vtables.values());result['rtti_vtable_candidates']=sum(map(len,vtables.values()));
        write_csv(a.out/'static-callers.csv',static);result['static_counts']={k:{'decoded':sum(r['family']==k and r['decoded_call'] for r in static),'listed':sum(r['family']==k and r['listed_in_patch'] for r in static),'decoded_not_listed':sum(r['family']==k and r['decoded_call'] and not r['listed_in_patch'] for r in static)} for k in TARGETS}
    (a.out/'summary.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k!='exe'},indent=2))
if __name__=='__main__':main()
