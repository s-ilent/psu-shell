#define NOMINMAX
#include <windows.h>
#include "imgui.h"
#include "../third_party/shaderwall-ui/ui_workspace.h"
#include "../settings/config_win32.h"
#include "../settings/controller_ui.h"
// Compile the production settings model and controller page together.
void draw(Config& c, HWND w, std::string& status)
{
    static ControllerPage p;
    p.draw(c, w, status);
}
