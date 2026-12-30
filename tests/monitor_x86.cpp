#include "../settings/monitor_catalog_win32.h"
int main()
{
    psuset::MonitorCatalog m;
    return m.selected(nullptr) ? 0 : 1;
}
