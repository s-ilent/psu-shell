#include <assert.h>
#include "../modules/post_boundary.h"
int main(void) {
    PostBoundary p={0};
    for(unsigned i=0;i<57;i++) assert(!post_enter(&p,i,i));
    assert(!post_enter(&p,57,58)); assert(p.reason==POST_BUCKET_MISMATCH&&p.category==57);
    assert(!post_enter(&p,58,58));
    post_reset(&p); assert(!p.reason&&!p.category&&!p.attempted&&!p.completed);
    assert(post_enter(&p,57,57)); assert(p.reason==POST_GATED&&p.category==57);
    assert(!post_enter(&p,58,58)); assert(!post_enter(&p,59,59));
    post_reset(&p); assert(post_enter(&p,59,59));
    for(int a=0;a<2;a++)for(int b=0;b<2;b++)for(int q=0;q<2;q++)
        assert(post_actions(a,b,q)==(q?0u:(unsigned)(a+2*b)));
    return 0;
}
