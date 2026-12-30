#ifndef PSU_POST_BOUNDARY_H
#define PSU_POST_BOUNDARY_H
/* Mark even an inadmissible first UI callback: later UI cannot be blurred. */
typedef struct { unsigned seen, category, reason, attempted, completed; } PostBoundary;
enum { POST_NO_CALLBACK, POST_BUCKET_MISMATCH, POST_GATED, POST_PENDING, POST_WRONG_TARGET, POST_DISPATCHED };
enum { POST_BLOOM=1, POST_GRADE=2 };
static inline void post_reset(PostBoundary* b) { b->seen=b->category=b->reason=b->attempted=b->completed=0; }
static inline int post_enter(PostBoundary* b,unsigned category,unsigned native_category)
{
    if (b->seen || category<57 || category>59) return 0;
    b->seen=1; b->category=category;
    b->reason=category==native_category?POST_GATED:POST_BUCKET_MISMATCH;
    return category==native_category;
}
static inline unsigned post_actions(int bloom,int grade,int poisoned)
{
    return poisoned ? 0u : (bloom?POST_BLOOM:0u)|(grade?POST_GRADE:0u);
}
#endif
