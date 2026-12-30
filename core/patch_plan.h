#ifndef PSU_PATCH_PLAN_H
#define PSU_PATCH_PLAN_H
/* Internal startup-only interface. Include after the existing u32/u8 ABI
   declarations. Plan and rollback records are private to patch_plan.c. */
#include "patch_diagnostic.h"
const PlanDiagnostic* plan_diagnostic(void);
const char* plan_error_name(PlanError kind);
void plan_set_error(PlanError kind);
int plan_validate(void);
int plan_declarations_valid(void);
int match_original(u32 addr,const u8* sig,u32 n);
int image_range(u32 addr, u32 n);
int match(u32 addr, const u8* sig, u32 n);
void encode_u32(u8* b, u32 value);
int check_u32(u32 site, u32 target);
int check_call(u32 site, u32 target);
void plan_reset(void);
int stage_patch(u32 site, const u8* bytes, u32 length);
int patch_call(u32 site, u32 target);
int patch_pointer(u32 site, u32 expected, u32 target);
int commit_plan(void);
void plan_set_image(u32 base, u32 size);
void plan_select_owner(u32 feature);
void plan_note_failure(u32 address);
u32 plan_failure_address(void);
u32 plan_write_count(void);
u32 plan_verified_count(void);
u32 plan_span_limit(void);
u32 plan_failed_owner(void);
u32 plan_conflict_owner(void);
#endif
