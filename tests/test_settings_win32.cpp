#include "../settings/self_test.h"
int main()
{
    try
    {
        std::puts(psuset::selftest::run().c_str());
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}
