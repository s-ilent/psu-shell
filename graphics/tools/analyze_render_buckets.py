"""Group observed draws by native callback bucket and address; no replay assumptions."""
import argparse,collections,json,re,zipfile

def analyze(lines):
    groups=collections.Counter(); frame=None; runs=[]
    for line in lines:
        if line.startswith('['):
            end=line.find('] ')
            if end>1:line=line[end+2:]
        d=dict(re.findall(r'(\w+)=([^\s]+)',line))
        if line.startswith('capture started'):frame=int(d['frame'])
        if line.startswith('present frame='):frame=int(d['frame'])+1
        if not line.startswith('draw_state '):continue
        typ=('shadow' if d.get('rt_fmt')=='111' else 'screen_space' if int(d.get('fvf','0'),16)&0xe==4 else 'depth_write' if d.get('z')==d.get('zwrite')=='1' else 'other')
        key=(frame,d.get('native_bucket','?'),d.get('render_bucket','?'),d.get('render_method','?'),typ,d.get('site','?'),d.get('vs_name','?'))
        groups[key]+=1
        if runs and runs[-1]['key']==key:runs[-1]['draws']+=1
        else:runs.append({'key':key,'draws':1})
    return {'columns':['frame','native_bucket','callback_bucket','callback','kind','site','vs_name'],'total':sum(groups.values()),'attributed':sum(n for k,n in groups.items() if k[3]!='?'),'groups':[{'key':k,'draws':n} for k,n in groups.most_common()],'ordered_runs':runs}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('capture');a=p.parse_args()
    if a.capture.lower().endswith('.zip'):
        with zipfile.ZipFile(a.capture) as z: lines=z.read('capture.log').decode(errors='replace').splitlines()
    else:
        with open(a.capture,errors='replace') as f:lines=f.readlines()
    print(json.dumps(analyze(lines),indent=2))
