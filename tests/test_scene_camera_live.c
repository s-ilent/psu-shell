#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#include "../core/scene_camera_live.h"
static u32 nodes[65][4],cores[65][0x134/4];
static unsigned reject_address,queries;
static u32 *access(u32 a,u32 bytes,int write){
    ++queries;
    if(a==reject_address)return 0;
    if(a>=0x1000&&a<0x1000+65*16&&!(a%16)&&bytes==16&&!write)return nodes[(a-0x1000)/16];
    if(a>=0x10000&&a<0x10000+65*0x200&&!(a%0x200)&&bytes==0x134&&write)return cores[(a-0x10000)/0x200];
    return 0;
}
#define N(i) (0x1000u+(i)*16u)
#define C(i) (0x10000u+(i)*0x200u)
#define DIRTY(i) cores[i][0x130/4]
static void init(unsigned n){
    memset(nodes,0,sizeof nodes);memset(cores,0,sizeof cores);reject_address=queries=0;
    for(unsigned i=0;i<n;i++){
        nodes[i][0]=i%3==0?1:2;nodes[i][1]=C(i);nodes[i][2]=i+1<n?N(i+1):0;cores[i][0]=3;DIRTY(i)=0x80000001;
    }
}
static int mark(unsigned n){return scene_live_mark(n?N(0):0,N(1),1,2,3,access);}
static void unchanged(unsigned n){for(unsigned i=0;i<n;i++)HOST_CHECK(DIRTY(i)==0x80000001);}
int main(void){
    unsigned cases=0;
    for(unsigned n=0;n<=64;n++){
        init(n);unsigned count=0;
        for(unsigned i=0;i<n;i++)count+=(i%3==0||i==1);
        HOST_CHECK(mark(n)==(int)count);
        for(unsigned i=0;i<n;i++)HOST_CHECK(DIRTY(i)==(i%3==0||i==1?0x80000003u:0x80000001u));
        HOST_CHECK(mark(n)==(int)count);cases++;
        for(unsigned i=0;i<n;i++){
            init(n);reject_address=N(i);HOST_CHECK(mark(n)==-1);unchanged(n);cases++;
            init(n);nodes[i][3]=1;HOST_CHECK(mark(n)==-1);unchanged(n);cases++;
            init(n);nodes[i][2]=N(i);HOST_CHECK(mark(n)==-1);unchanged(n);cases++;
            if(i){init(n);nodes[i][1]=C(0);HOST_CHECK(mark(n)==-1);unchanged(n);cases++;}
            if(i%3==0||i==1){
                init(n);reject_address=C(i);HOST_CHECK(mark(n)==-1);unchanged(n);cases++;
                init(n);cores[i][0]=4;HOST_CHECK(mark(n)==-1);unchanged(n);cases++;
            }
        }
    }
    init(65);HOST_CHECK(mark(65)==-1);unchanged(65);cases++;
    init(3);nodes[0][1]=0;HOST_CHECK(mark(3)==1&&DIRTY(0)==0x80000001&&DIRTY(1)==0x80000003);cases++;
    printf("PASS: %u native list/dirty-plan cases; all rejected transactions preserve every dirty word\n",cases);
    return 0;
}
