#include <assert.h>
#include "dof_boundary.h"
int main(void)
{
    DofBoundary b;
    dof_boundary_reset(&b);
    assert(!dof_boundary_post(&b, 39, 39, 1, 0, 0));
    assert(!dof_boundary_post(&b, 40, 39, 1, 0, 0));
    assert(!b.post_seen);
    assert(dof_boundary_post(&b, 40, 40, 1, 0, 0)); /* native owner absent */
    assert(!dof_boundary_post(&b, 40, 40, 1, 0, 0));
    assert(!dof_boundary_post(&b, 57, 57, 1, 0, 0));
    dof_boundary_reset(&b);
    dof_boundary_leave(&b, 39, 0, 100, 100); /* native update, no draw */
    assert(dof_boundary_post(&b, 40, 40, 1, 0, 0));
    dof_boundary_reset(&b);
    dof_boundary_leave(&b, 39, 0, 100, 101);
    assert(!dof_boundary_post(&b, 40, 40, 1, 0, 0)); /* native already drew */
    assert(b.post_seen);
    dof_boundary_reset(&b);
    dof_boundary_leave(&b, 39, 1, 100, 101);
    assert(!dof_boundary_post(&b, 40, 40, 1, 1, 0)); /* replacement already drew */
    dof_boundary_reset(&b);
    dof_boundary_leave(&b, 38, 0, 100, 101);
    assert(dof_boundary_post(&b, 57, 57, 2, 0, 0)); /* no intervening callbacks */
    dof_boundary_reset(&b);
    assert(!dof_boundary_post(&b, 40, 40, 0, 0, 0)); /* disabled */
    assert(!dof_boundary_post(&b, 60, 60, 1, 0, 0)); /* outside admitted range */
    assert(!dof_boundary_post(&b, 40, 40, 1, 0, 1)); /* latched failure */
    dof_boundary_reset(&b);
    assert(dof_boundary_post(&b, 40, 40, 3, 0, 0)); /* fresh scene */
    dof_boundary_reset(&b);
    assert(!dof_boundary_post(&b, 57, 56, 1, 0, 0));
    assert(b.post_seen);
    assert(!dof_boundary_post(&b, 58, 58, 1, 0, 0));
    return 0;
}
