#define NOMINMAX
#include "../settings/controller_probe.h"
int main()
{
    psupad::Probe p;
    p.start(L"C:\\PSU");
    p.poll(0, true);
    return p.mapped();
}
