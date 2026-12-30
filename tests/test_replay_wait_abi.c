#include "../modules/highfps/replay_budget.h"
static BReplayBudget b;
unsigned credit(unsigned long long start, unsigned long long target, unsigned long long end, int ok)
{
    return b_budget_wait_credit(start, target, end, ok);
}
void observe(unsigned long long elapsed, unsigned wait)
{
    b_budget_observe_work(&b, elapsed, wait);
}
unsigned estimate(void)
{
    return b.estimate;
}
void begin(unsigned freq, unsigned ordinary)
{
    b_budget_begin(&b, freq, ordinary);
}
int allow(unsigned offset, unsigned elapsed)
{
    return b_budget_allow(&b, offset, elapsed);
}
