"""Equation tests only; no Xbox driver or shader compiler emulation."""
import math, random, struct, json
f=lambda x:struct.unpack('f',struct.pack('f',x))[0]
r=random.Random(360)
weights=[4,2,1,2,1,2,1,2,1] # original centre and clockwise sequence
assert sum(weights)==16
for _ in range(10000):
    s=[r.uniform(-2,4) for _ in weights]; p=r.uniform(.01,10)
    native=(s[0]*p+sum(v*p*w/4 for v,w in zip(s[1:],weights[1:])))/(4*p)
    modern=sum(v*w for v,w in zip(s,weights))/16
    assert math.isclose(native,modern,abs_tol=1e-12)
profiles=[]
for t,c in [(f(.993),f(1)),(f(.99),f(.85))]:
    scale=f(1/f(1-t))
    raw=lambda z:min(c,(z-t)*scale)**3
    safe=lambda z:max(0,min(c,(z-t)*scale))**3
    for i in range(10001):
        z=i/10000
        assert math.isclose(max(0,raw(z)),safe(z),abs_tol=1e-12)
    profiles.append(dict(threshold=t,scale=scale,cap_before_cube=c,maximum_safe_alpha=c**3,half_of_maximum_depth=t+c*2**(-1/3)/scale))
print(json.dumps(dict(blur_cases=10000,alpha_cases=20002,profiles=profiles),indent=2))
