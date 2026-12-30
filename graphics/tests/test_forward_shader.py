"""Forward policy source audit and scalar reference test; not HLSL compilation."""
from pathlib import Path
import re, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
sources=[root/'shaders/materials/legacy_lit_ps.hlsl',root/'shaders/native/native_scene_ao_ps.hlsl']
policy=root/'modules/forward_shader_policy.inc'
entries=re.findall(r'"(\w+)"',policy.read_text())
assert len(entries)==len(set(entries))==15

def functions(src):
    out={}
    for m in re.finditer(r'\b(?:float[1-4]?|bool|LitInputs|SceneMaterial)\s+(\w+)\s*\([^{};]*\)\s*(?::\s*\w+)?\s*\{',src):
        start=m.end()-1; depth=1; end=start+1
        while depth:
            depth+=(src[end]=='{')-(src[end]=='}');end+=1
        out[m[1]]=src[start:end]
    return out

def reachable(funcs,entry):
    seen=set(); todo=[entry]
    while todo:
        f=todo.pop()
        if f in seen: continue
        seen.add(f);todo.extend(set(re.findall(r'\b(\w+)\s*\(',funcs[f])) & funcs.keys())
    return '\n'.join(funcs[f] for f in seen)

with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp)
    pre=lambda define:'\n'.join(subprocess.check_output(['clang','-E','-P','-x','c',*define,str(source)],text=True) for source in sources)
    forward=functions(pre(['-DPSU_FORWARD_AO=1']));replay=functions(pre([]))
    for entry in entries:
        f=reachable(forward,entry);r=reachable(replay,entry)
        assert 'ForwardVisibility(' in f and not re.search(r'\b(?:clip|discard)\b',f),entry
        assert 'WorldScene' not in f and 'clip(' in r,entry
    vis=forward['ForwardVisibility']
    assert vis.index('AOPolicy.w')<vis.index('tex2Dlod')<vis.index('ForwardGeometryMatches(')<vis.index('AOAt(')
    assert vis.count('return 1;')==3
    assert 'ForwardVisibility(' not in reachable(replay,'LitAOReplacePS')
    # Compile the exact scalar predicate body from the forward HLSL in C.
    c=tmp/'predicate.c'; exe=tmp/'predicate'
    c.write_text('''#include <assert.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#define abs fabsf
#define max fmaxf
static bool ForwardGeometryMatches(float storedDepth,float eyeDepth,float normalDot)'''+forward['ForwardGeometryMatches']+'''
int main(void){unsigned checks=0;
 float z[]={0,-1,.01f,1,10,50,100,65504,65505,INFINITY,NAN};
 float d[]={0,-1,.01f,.049f,.05f,.051f,.1f,1,INFINITY,NAN};
 float n[]={-1,0,.9499f,.95f,.9501f,1,NAN};
 for(unsigned i=0;i<sizeof z/sizeof *z;i++)for(unsigned j=0;j<sizeof d/sizeof *d;j++)for(unsigned k=0;k<sizeof n/sizeof *n;k++)for(int sign=-1;sign<=1;sign+=2){
 float stored=z[i]+sign*d[j];
 int expect=isfinite(z[i])&&z[i]>0&&z[i]<=65504&&isfinite(stored)&&stored>0&&stored<=65504&&fabsf(stored-z[i])<=fmaxf(.05f,z[i]*.0015f)&&n[k]>=.95f;
 assert(ForwardGeometryMatches(stored,z[i],n[k])==expect);checks++;}
 printf("%u forward depth/normal boundary checks PASS\\n",checks);return 0;}
''')
    subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(c),'-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('15 forward entry call graphs contain no discard and no scene-colour dependency; replay retains clip policy PASS')
