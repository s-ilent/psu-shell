from pathlib import Path
import subprocess,tempfile,os
root=Path(__file__).resolve().parent
code=r'''
#include <assert.h>
/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include "modules/bloom_plan.inc"
int main(void){unsigned n=0; BPPlan p;
for(unsigned w=1;w<=8192;w=w*2+1)for(unsigned h=1;h<=4320;h=h*2+1)for(unsigned l=1;l<=7;l++){
 HOST_CHECK(bp_build(&p,w,h,l));unsigned ready=1,prev=0;
 HOST_CHECK(p.levels<=l&&p.count==2*p.levels);
 for(unsigned i=0;i<p.count;i++){
 BPPass a=p.pass[i];HOST_CHECK(a.dst!=a.src&&a.dst!=a.coarse);HOST_CHECK(ready&(1u<<a.src));HOST_CHECK(!(ready&(1u<<a.dst)));if(a.kind){HOST_CHECK(ready&(1u<<a.coarse));}
 HOST_CHECK(a.size.w==p.size[a.dst].w&&a.size.h==p.size[a.dst].h);ready|=1u<<a.dst;
 if(a.kind==0){HOST_CHECK(a.src==prev);HOST_CHECK(a.size.w==(p.size[a.src].w+1)/2);HOST_CHECK(a.size.h==(p.size[a.src].h+1)/2);prev=a.dst;}
 n++;
 }HOST_CHECK(p.pass[p.count-1].kind==2&&p.pass[p.count-1].dst==1);
 bp_in_place(&p);ready=1;unsigned destinations=0;
 for(unsigned i=0;i<p.count;i++){
 BPPass a=p.pass[i];HOST_CHECK(a.dst!=a.src&&a.dst!=a.coarse);
 HOST_CHECK(ready&(1u<<a.src));HOST_CHECK(a.dst<=1+p.levels);
 if(a.kind==3){HOST_CHECK(ready&(1u<<a.dst));HOST_CHECK(a.coarse==0);HOST_CHECK(a.src==a.dst+1);}
 else {HOST_CHECK(!(ready&(1u<<a.dst)));if(a.kind==2)HOST_CHECK(a.coarse==2);}
 if(a.dst!=1)destinations|=1u<<a.dst;
 ready|=1u<<a.dst;
 }HOST_CHECK(destinations==((1u<<(p.levels+2))-4u));
 }
 HOST_CHECK(!bp_build(&p,0,1,1));HOST_CHECK(!bp_build(&p,1,1,8));HOST_CHECK(!bp_build(&p,16385,1,1));
 printf("%u bloom pass graph checks PASS\n",n);}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.c';p.write_text(code);out=Path(t)/'test'
 subprocess.run([os.environ.get('CC','cc'),'-std=c99','-Wall','-Wextra','-Werror','-I',str(root),str(p),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
