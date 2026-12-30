/* Independent native input lifecycle and foreground service. Only this
   production translation unit owns observer and mouse-capture state. */
#include "../profiles/selected.h"
#include "win32_abi.inc"
#include "../core/input_lifecycle.h"
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
#define PSU_INPUT_LINKAGE
#include "../core/input_focus.inc"
#include "../core/input_lifecycle.inc"
#include "input_lifecycle.inc"
