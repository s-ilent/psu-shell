#!/usr/bin/env python3
"""Collapse diagnostic logs to frame/pass summaries. Pointer mappings are
observations, not lifetime proofs; duplicated logs should be split first."""
import argparse,json
from collections import Counter
from pathlib import Path

def analyze(lines):
    shaders={};surface_owner={};resources={};effect_passes={};frames=[];draws=Counter();active=None;caps=[];effect_params=[];warnings=[];state=None;pass_draws=[];targets=[]
    for line in lines:
        parts=line.split();
        if not parts: continue
        kind=parts[0]; fields=dict(p.split('=',1) for p in parts[1:] if '=' in p)
        if kind in ('create_vs','create_ps','observed_vs','observed_ps') and 'fnv1a' in fields: shaders[fields['ptr']]=fields['fnv1a']+'/'+fields['bytes']
        elif kind in ('create_rt','create_depth','create_rt_texture'): resources[fields.get('ptr')]=fields
        elif kind=='rt_texture_level0': surface_owner[fields['surface']]=fields['texture']
        elif kind=='effect_param': effect_params.append(fields)
        elif kind=='effect_pass': effect_passes[(fields['ptr'],fields.get('tech','?'),fields['index'])]=fields
        elif kind=='msaa_caps': caps.append(fields)
        elif kind=='begin_pass': active=(fields['ptr'],fields.get('tech','?'),fields['index'])
        elif kind=='begin_pass_result' and fields.get('hr','0x0').lower()!='0x00000000': active=None
        elif kind=='end_pass': active=None
        elif kind=='target' or kind=='depth': targets.append({'event':kind,**fields})
        elif kind=='draw_state': state=fields
        elif kind=='frame' and 'event limit reached' in line: warnings.append(line.strip())
        elif kind in ('draw','draw_indexed','draw_up','draw_indexed_up'):
            if state is None: continue
            vs=shaders.get(state.get('vs'),state.get('vs','?'));ps=shaders.get(state.get('ps'),state.get('ps','?')); rt=state.get('rt','?');tex=state.get('tex0','?')
            key=(active[1] if active else '?',vs,ps,rt,tex,state.get('alpha_test','?'),state.get('blend','?'),state.get('src','?'),state.get('dst','?'))
            draws[key]+=1
            site=state.get('site')
            if site:
                address=int(site,16)
                region='TGlare' if 0x49e100<=address<0x49f100 else 'native_effect' if address<0x500000 else 'native_mesh_or_primitive'
                pass_draws.append({'region':region,'kind':kind,**state,'vs_identity':vs,'ps_identity':ps,'primitives':fields.get('primitives')})
                for i in range(4):
                    if f'tex{i}_surface' in state:surface_owner[state[f'tex{i}_surface']]=state[f'tex{i}']
            state=None
        elif kind=='present':
            frames.append({'present':fields,'groups':[dict(zip(('technique','vs','ps','rt','tex0','alpha_test','blend','src','dst','draws'),(*k,n))) for k,n in draws.items()],'target_events':targets,'native_effect_draws':[p for p in pass_draws if p['region'] in ('TGlare','native_effect')],'native_draw_count':len(pass_draws)});draws.clear();state=None;active=None;targets=[];pass_draws=[]
            if fields.get('detail_truncated')=='1':warnings.append('Frame '+fields.get('frame','?')+' reached trace event limit; incomplete coverage')
    if draws:warnings.append('Unterminated frame; trailing groups omitted')
    if not frames:warnings.append('No captured Present records')
    return {'frames':frames,'msaa_caps':caps,'resources':resources,'surface_owner':surface_owner,'effect_passes':list(effect_passes.values()),'effect_params':effect_params,'warnings':warnings}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('log',type=Path);a=p.parse_args();print(json.dumps(analyze(a.log.read_text(errors='replace').splitlines()),indent=2))
