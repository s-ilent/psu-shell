#ifndef PSU_PATCH_DIAGNOSTIC_H
#define PSU_PATCH_DIAGNOSTIC_H
/* Stable startup diagnostic identities; never conflate a plugin defect
 * with an unknown executable. Include after the project u32 ABI type. */
typedef enum {
    PLAN_OK, PLAN_PROFILE_UNKNOWN, PLAN_PROFILE_UNSUPPORTED, PLAN_CONFIG_INVALID,
    PLAN_INVALID_RANGE, PLAN_CAPACITY, PLAN_SIGNATURE_MISMATCH,
    PLAN_SIGNATURE_CONFLICT, PLAN_WRITE_CONFLICT, PLAN_DEPENDENCY_CONFLICT,
    PLAN_UNVERIFIED_WRITE, PLAN_STALE_BYTES, PLAN_PREPARE_FAILED,
    PLAN_WRITE_ROLLED_BACK, PLAN_ROLLBACK_INCOMPLETE
} PlanError;
typedef struct {
    PlanError kind;
    u32 owner, other_owner, address, length, other_address, other_length;
    u32 reject_mask;
} PlanDiagnostic;
#endif
