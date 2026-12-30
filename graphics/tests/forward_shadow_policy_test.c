#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t u32;
#include "forward_shadow_policy.inc"
int main(void){unsigned n=0;for(u32 f=0;f<3;f++)for(u32 p=0;p<5;p++)for(u32 g=0;g<3;g++)for(u32 e=0;e<5;e++)for(u32 next=0;next<5;next++)for(int ok=0;ok<2;ok++){
FWShadowPhase s={f,p};int pass=ok&&f==g&&p==e;assert(fw_shadow_advance(&s,g,e,next,ok)==pass);assert(s.phase==(pass?next:0)&&s.frame==(pass?f:0));assert(fw_shadow_phase_ready(&s,g)==(pass&&next==FW_SHADOW_READY));n++;}
puts("shadow writer phase exhaustive checks PASS");printf("%u combinations\n",n);}
