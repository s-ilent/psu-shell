#!/usr/bin/env python3
"""Summarize captured frames and verify shader dumps, without treating absent calls as absent rendering."""
import argparse, collections, json, re, struct, zipfile

def fields(line): return dict(re.findall(r'(\w+)=([^ ]+)',line))
def strip_area(line):
    if line.startswith('['):
        end=line.find('] ')
        if end>1:return line[end+2:]
    return line
def fnv(data):
    h=2166136261
    for b in data: h=((h^b)*16777619)&0xffffffff
    return h

def summarize(z):
    entries=z.namelist()
    log=[]
    for name in sorted(entries):
        if name in ('psu-graphics-trace.log','session.log','capture.log') or re.fullmatch(r'psu-graphics-capture-\d+\.log',name):
            log+=z.read(name).decode(errors='replace').splitlines()
    log=[strip_area(line) for line in log]
    names={}; shader_records=[]; dumps=[]; captures=[]
    for line in log:
        d=fields(line)
        if line.startswith('shader_name '): names[d['ptr']]=d
        if line.startswith(('create_vs ','create_ps ')) and 'fnv1a' in d:
            n=names.get(d['ptr'],{});shader_records.append({**d,'name':n.get('name'),'index':n.get('index')})
    for name in entries:
        m=re.fullmatch(r'psu-shader-(0x[\dA-Fa-f]+)-(0x[\dA-Fa-f]+)-(\d+)\.bin',name)
        if m:
            b=z.read(name);version,h,size=int(m[1],16),int(m[2],16),int(m[3]);assert len(b)==size and struct.unpack_from('<I',b)[0]==version and fnv(b)==h,name
            dumps.append({'file':name,'hash':h,'size':size,'version':version})
    identities={(d['hash'],d['size'],d['version']) for d in dumps}
    for s in shader_records: s['dump_verified']=(int(s['fnv1a'],16),int(s['bytes']),int(s['version'],16)) in identities
    capture_names=[name for name in sorted(entries)
                   if re.fullmatch(r'psu-graphics-capture-\d+\.log',name) or name in ('capture.log','psu-graphics-trace.log')]
    if not capture_names and 'session.log' in entries:
        capture_names=['session.log']
    for name in capture_names:
        groups=collections.Counter();surfaces={};frames=[];effects=[];fixed=0;draws=0;candidate=0
        for line in z.read(name).decode(errors='replace').splitlines():
            line=strip_area(line)
            d=fields(line)
            if line.startswith('draw_state '):
                draws+=1;groups[d.get('ps_name','?')]+=1;fixed+=int(d.get('ps','0x1'),16)==0
                for prefix in ('rt','depth'):
                    if prefix+'_fmt' in d: surfaces[d[prefix]]={k:d.get(prefix+'_'+k) for k in ('w','h','fmt','ms')}
                if d.get('site') in ('0x007248B3','0x00724947') and d.get('z')=='1' and d.get('min')=='2' and d.get('mip') in ('1','2'):candidate+=1
                if int(d.get('site','0'),16)<0x500000:
                    e={k:d.get(k) for k in ('site','rt','tex0_surface','ps_name','blend','src','dst','z')}
                    if e not in effects:effects.append(e)
            elif line.startswith('present '): frames.append(d)
        captures.append({'name':name,'frames':frames,'draws':draws,'fixed_ps':fixed,'potential_af_draws':candidate,'shader_counts':dict(groups),'surfaces':surfaces,'effect_draws':effects})
    return {'captures':captures,'shader_records':shader_records,'verified_dumps':dumps}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('archive');a=p.parse_args()
    with zipfile.ZipFile(a.archive) as z:print(json.dumps(summarize(z),indent=2))
