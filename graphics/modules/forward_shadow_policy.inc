/* A shadow texture is usable only after the complete known writer transaction. */
enum {FW_SHADOW_EMPTY, FW_SHADOW_BOUND, FW_SHADOW_CLEARED, FW_SHADOW_DETACHED, FW_SHADOW_READY};
typedef struct {u32 frame, phase;} FWShadowPhase;
static void fw_shadow_reset_phase(FWShadowPhase*p){p->frame=0;p->phase=FW_SHADOW_EMPTY;}
static int fw_shadow_advance(FWShadowPhase*p,u32 frame,u32 expected,u32 next,int success){
    if(!success||p->frame!=frame||p->phase!=expected){fw_shadow_reset_phase(p);return 0;}
    p->phase=next;return 1;
}
static int fw_shadow_phase_ready(const FWShadowPhase*p,u32 frame){return p->frame==frame&&p->phase==FW_SHADOW_READY;}
