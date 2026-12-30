#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define N 8
typedef struct {u32 pending[N],state[N],attempts[N],submissions[N],draws[N],order[N],n;int fail_apply,fail_bind,fail_draw,fail_base;u32 current,enhanced; } Mock;
static int fw_is_pending(void*p,u32 i){return ((Mock*)p)->pending[i];}
static int fw_apply(void*p,u32 i){Mock*m=p;m->enhanced=0;m->current=i;m->attempts[i]++;return m->fail_apply!=(int)i||m->attempts[i]>1;}
static int fw_bind_ao(void*p,u32 i){Mock*m=p;assert(m->current==i);m->enhanced=1;return m->fail_bind!=(int)i;}
static int fw_draw(void*p,u32 i){Mock*m=p;assert(m->current==i);assert(++m->submissions[i]==1);if((m->enhanced&&m->fail_draw==(int)i)||(!m->enhanced&&m->fail_base==(int)i))return 0;assert(!m->draws[i]);m->draws[i]++;m->order[m->n++]=i;return 1;}
static void fw_complete(void*p,u32 i,int ao){Mock*m=p;assert(m->pending[i]);m->pending[i]=0;m->state[i]=ao+2;}
#include "forward_pending.inc"
int main(void){unsigned cases=0;
 for(u32 mask=0;mask<256;mask++)for(int mode=0;mode<2;mode++)for(int fail=-1;fail<N;fail++)for(int kind=0;kind<4;kind++){
  Mock m={0};m.fail_apply=m.fail_bind=m.fail_draw=m.fail_base=-1;
  if(kind==0)m.fail_apply=fail;else if(kind==1)m.fail_bind=fail;else if(kind==2)m.fail_draw=fail;else m.fail_base=fail;
  for(u32 i=0;i<N;i++)m.pending[i]=(mask>>i)&1;
  int ok=fw_run_suffix(0,N,mode,&m);unsigned next=0,loss=0;int ao=mode;
  for(u32 i=0;i<N;i++)if(mask&(1u<<i)){
   assert(!m.pending[i]);int attempted_ao=ao&&((int)i!=m.fail_apply&&(int)i!=m.fail_bind);
   int lost=attempted_ao&&(int)i==m.fail_draw;
   if(ao&&((int)i==m.fail_apply||(int)i==m.fail_bind||(int)i==m.fail_draw))ao=0;
   lost|=!attempted_ao&&!ao&&((int)i==m.fail_base||((int)i==m.fail_apply&&!mode));
   if(lost){assert(m.state[i]==1&&!m.draws[i]);loss++;}else{assert(m.draws[i]==1&&m.state[i]==(ao?3:2)&&m.order[next++]==i);}
  }
  assert(ok==!loss&&m.n==next);cases++;
 }
 printf("%u suffix schedules: original order, no duplicate success, neutral fallback and persistent failure accounting PASS\n",cases);return 0;
}
