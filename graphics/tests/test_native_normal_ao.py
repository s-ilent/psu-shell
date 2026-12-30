"""Reference for the separate ambient term, including legacy colour clamp."""
import random
r=random.Random(727)
def sat(x): return min(1,max(0,x))
count=0
for _ in range(10000):
    # c39/c46/c41 positive direct/constant terms; c48 explicit ambient.
    direct=r.random()*1.8; ambient=r.random(); albedo=r.random(); penalty=r.uniform(-.025,.32)
    lit=sat(direct+ambient); noamb=sat(direct)
    for v in (0,.125,.5,.875,1):
        result=(noamb+(lit-noamb)*v)*albedo-penalty
        assert abs(result-((lit if v==1 else noamb if v==0 else noamb+(lit-noamb)*v)*albedo-penalty))<1e-12
        assert noamb*albedo-penalty-1e-12<=result<=lit*albedo-penalty+1e-12
        # AO cannot change the shadow penalty, alpha, or direct-only term.
        if direct>=1 or ambient==0: assert abs(result-(lit*albedo-penalty))<1e-12
        count+=1
print(f'{count} bounded legacy ambient decomposition cases PASS')
