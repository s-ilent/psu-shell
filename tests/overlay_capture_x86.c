/* Independent caller of the real native input owner. The controller ABI
   fixture lives in ca_x86.c; do not duplicate controller state here. */
#include "../modules/win32_abi.inc"
#include "../core/input_lifecycle.h"
int test_mouse(void* d, void* b)
{
    return hook_input_mouse_state(d, 20, b);
}
