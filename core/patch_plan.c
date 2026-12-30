/* The existing startup transaction has one production owner. */
#include "../modules/win32_abi.inc"
#include "patch_plan.h"
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
static u32 failed_address;
#define PSU_PLAN_LINKAGE
#include "patch_journal.inc"
#include "patch_plan.inc"
