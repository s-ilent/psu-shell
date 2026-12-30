/* Shared startup patch plan. All validation/staging is read-only; commit is
   a single startup transaction. No late/live code patching through this API. */
#ifndef PSU_PLAN_LINKAGE
#define PSU_PLAN_LINKAGE static
#endif
#include "patch_diagnostic.h"
#define PATCH_MAX_BYTES 32
#define PATCH_MAX_RECORDS 1024
typedef struct
{
    u32 site, length, feature, original_only;
    u8 bytes[PATCH_MAX_BYTES];
} VerifiedSpan;
typedef struct
{
    u32 site, length, feature;
    u8 expected[PATCH_MAX_BYTES], replacement[PATCH_MAX_BYTES];
} PlannedPatch;
/* The combined UI/graphics/input plan exceeds 2048 dependency spans. */
static VerifiedSpan verified[4096];
static u32 verified_count;
static PlannedPatch plan[PATCH_MAX_RECORDS];
static u32 plan_count, plan_feature, failed_feature, conflict_feature;
static u32 image_base, image_size;
static PlanDiagnostic plan_diag,plan_latched;
static u32 owner_mask(u32 owner){return owner>0&&owner<32?1u<<owner:0;}
static void plan_error(PlanError kind,u32 owner,u32 address,u32 length,
                       u32 other,u32 other_address,u32 other_length,u32 reject)
{
    plan_diag.kind=kind;plan_diag.owner=owner;plan_diag.other_owner=other;
    plan_diag.address=address;plan_diag.length=length;
    plan_diag.other_address=other_address;plan_diag.other_length=other_length;
    plan_diag.reject_mask=reject;
    failed_address=address;failed_feature=owner;conflict_feature=other;
    /* A native signature mismatch can be an intentional variant probe.
       Structural declaration errors can never be recovered within a plan. */
    if(plan_latched.kind==PLAN_OK &&
       (kind==PLAN_INVALID_RANGE||kind==PLAN_CAPACITY||kind==PLAN_SIGNATURE_CONFLICT||
        kind==PLAN_WRITE_CONFLICT||kind==PLAN_DEPENDENCY_CONFLICT||
        kind==PLAN_UNVERIFIED_WRITE||kind==PLAN_STALE_BYTES))plan_latched=plan_diag;
}
PSU_PLAN_LINKAGE int plan_declarations_valid(void)
{
    if(plan_latched.kind==PLAN_OK)return 1;
    plan_diag=plan_latched;failed_address=plan_diag.address;
    failed_feature=plan_diag.owner;conflict_feature=plan_diag.other_owner;
    return 0;
}
PSU_PLAN_LINKAGE const PlanDiagnostic* plan_diagnostic(void){return &plan_diag;}
PSU_PLAN_LINKAGE void plan_set_error(PlanError kind)
{
    plan_error(kind,plan_feature,failed_address,0,0,0,0,owner_mask(plan_feature));
}
PSU_PLAN_LINKAGE const char* plan_error_name(PlanError kind)
{
    switch(kind){
    case PLAN_OK:return "OK";
    case PLAN_PROFILE_UNKNOWN:return "PROFILE_UNKNOWN";
    case PLAN_PROFILE_UNSUPPORTED:return "PROFILE_UNSUPPORTED";
    case PLAN_CONFIG_INVALID:return "CONFIG_INVALID";
    case PLAN_INVALID_RANGE:return "INVALID_PATCH_RANGE";
    case PLAN_CAPACITY:return "PLANNER_CAPACITY";
    case PLAN_SIGNATURE_MISMATCH:return "NATIVE_SIGNATURE_MISMATCH";
    case PLAN_SIGNATURE_CONFLICT:return "PLUGIN_SIGNATURE_CONFLICT";
    case PLAN_WRITE_CONFLICT:return "PATCH_WRITE_CONFLICT";
    case PLAN_DEPENDENCY_CONFLICT:return "PATCH_DEPENDENCY_CONFLICT";
    case PLAN_UNVERIFIED_WRITE:return "UNVERIFIED_PATCH_WRITE";
    case PLAN_STALE_BYTES:return "NATIVE_BYTES_CHANGED";
    case PLAN_PREPARE_FAILED:return "FEATURE_PREPARE_FAILED";
    case PLAN_WRITE_ROLLED_BACK:return "PATCH_WRITE_FAILED_ROLLED_BACK";
    case PLAN_ROLLBACK_INCOMPLETE:return "PATCH_ROLLBACK_INCOMPLETE";
    default:return "UNKNOWN_INSTALL_ERROR";
    }
}
static int ranges_overlap(u32 a,u32 an,u32 b,u32 bn)
{
    return a<=b ? b-a<an : a-b<bn;
}
PSU_PLAN_LINKAGE int image_range(u32 addr, u32 n)
{
    return n && addr >= image_base && n <= image_size && addr - image_base <= image_size - n;
}
static int bytes_equal(const u8* a, const u8* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static int match_span(u32 addr,const u8* sig,u32 n,u32 original_only)
{
    u32 i,j,start,end;
    VerifiedSpan* v;
    if(!sig||!image_range(addr,n)||n>PATCH_MAX_BYTES){
        plan_error(PLAN_INVALID_RANGE,plan_feature,addr,n,0,0,0,owner_mask(plan_feature));return 0;
    }
    if(verified_count==COUNT(verified)){
        plan_error(PLAN_CAPACITY,plan_feature,addr,n,0,0,0,owner_mask(plan_feature));return 0;
    }
    /* Conflicting declarations are a plugin defect even before inspecting
       native bytes. Both declarations must agree on the original image. */
    for(i=0;i<verified_count;++i){
        v=&verified[i];
        if(!ranges_overlap(addr,n,v->site,v->length))continue;
        start=addr>v->site?addr:v->site;
        end=n-(start-addr);j=v->length-(start-v->site);if(j<end)end=j;
        for(j=0;j<end;++j)if(sig[start-addr+j]!=v->bytes[start-v->site+j]){
            plan_error(PLAN_SIGNATURE_CONFLICT,plan_feature,addr,n,v->feature,v->site,v->length,
                       owner_mask(plan_feature)|owner_mask(v->feature));return 0;
        }
    }
    for(i=0;i<n;++i)if(((const u8*)addr)[i]!=sig[i]){
        plan_error(PLAN_SIGNATURE_MISMATCH,plan_feature,addr+i,1,0,0,0,owner_mask(plan_feature));return 0;
    }
    v=&verified[verified_count++];v->site=addr;v->length=n;v->feature=plan_feature;v->original_only=original_only;
    for(i=0;i<n;++i)((volatile u8*)v->bytes)[i]=sig[i];
    return 1;
}
PSU_PLAN_LINKAGE int match(u32 addr,const u8* sig,u32 n){return match_span(addr,sig,n,0);}
/* Only for an explicitly reviewed ORIGINAL-image identity check. Never
 * use this for instructions a hook calls, replays or otherwise relies on. */
PSU_PLAN_LINKAGE int match_original(u32 addr,const u8* sig,u32 n){return match_span(addr,sig,n,1);}
PSU_PLAN_LINKAGE void encode_u32(u8* b, u32 value)
{
    u32 i;
    for (i = 0; i < 4; i++)
        b[i] = (u8)(value >> (8 * i));
}
PSU_PLAN_LINKAGE int check_u32(u32 site, u32 target)
{
    u8 b[4];
    encode_u32(b, target);
    return match(site, b, 4);
}
PSU_PLAN_LINKAGE int check_call(u32 site, u32 target)
{
    u8 b[5];
    b[0] = 0xe8;
    encode_u32(b + 1, target - site - 5);
    return match(site, b, 5);
}
PSU_PLAN_LINKAGE void plan_reset(void)
{
    plan_count = verified_count = plan_feature = failed_feature = conflict_feature = failed_address = 0;
    plan_latched.kind=PLAN_OK;
    plan_error(PLAN_OK,0,0,0,0,0,0,0);
}
PSU_PLAN_LINKAGE int stage_patch(u32 site, const u8* bytes, u32 length)
{
    u32 i, j;
    PlannedPatch* p;
    const VerifiedSpan* v = 0;
    failed_feature = plan_feature;
    if (!bytes || !image_range(site,length) || length>PATCH_MAX_BYTES) {
        plan_error(PLAN_INVALID_RANGE,plan_feature,site,length,0,0,0,owner_mask(plan_feature));return 0;
    }
    if(plan_count==COUNT(plan)){
        plan_error(PLAN_CAPACITY,plan_feature,site,length,0,0,0,owner_mask(plan_feature));return 0;
    }
    for (i = 0; i < plan_count; i++)
        if(ranges_overlap(site,length,plan[i].site,plan[i].length)){
            plan_error(PLAN_WRITE_CONFLICT,plan_feature,site,length,plan[i].feature,plan[i].site,plan[i].length,
                       owner_mask(plan_feature)|owner_mask(plan[i].feature));return 0;
        }
    for (i = 0; i < verified_count; i++)
        if (verified[i].feature==plan_feature && site >= verified[i].site && length <= verified[i].length &&
            site - verified[i].site <= verified[i].length - length)
        {
            v = &verified[i];
            break;
        }
    if(!v){
        plan_error(PLAN_UNVERIFIED_WRITE,plan_feature,site,length,0,0,0,owner_mask(plan_feature));return 0;
    }
    if(!bytes_equal((const u8*)site,v->bytes+(site-v->site),length)){
        plan_error(PLAN_STALE_BYTES,plan_feature,site,length,0,0,0,owner_mask(plan_feature));return 0;
    }
    p = &plan[plan_count++];
    p->site = site;
    p->length = length;
    p->feature = plan_feature;
    for (j = 0; j < length; j++)
    {
        p->expected[j] = v->bytes[site - v->site + j];
        p->replacement[j] = bytes[j];
    }
    return 1;
}
PSU_PLAN_LINKAGE int patch_call(u32 site, u32 target)
{
    u8 b[5];
    b[0] = 0xe8;
    encode_u32(b + 1, target - site - 5);
    return stage_patch(site, b, 5);
}
PSU_PLAN_LINKAGE int patch_pointer(u32 site, u32 expected, u32 target)
{
    u8 b[4];
    encode_u32(b, target);
    return check_u32(site, expected) && stage_patch(site, b, 4);
}
/* Recheck all ABI dependencies and staged originals before any write. Split page-crossing spans
   to preserve each page's protection independently. */
PSU_PLAN_LINKAGE int plan_validate(void)
{
    u32 i,j;
    PlannedPatch* p;
    VerifiedSpan* v;
    if(!plan_declarations_valid())return -1;
    for (i = 0; i < verified_count; i++)
    {
        v = &verified[i];
        if (!bytes_equal((const u8*)v->site, v->bytes, v->length))
        {
            plan_error(PLAN_STALE_BYTES,v->feature,v->site,v->length,0,0,0,owner_mask(v->feature));
            return -1;
        }
    }
    for (i = 0; i < plan_count; i++)
    {
        p = &plan[i];
        if (!bytes_equal((const u8*)p->site, p->expected, p->length))
        {
            plan_error(PLAN_STALE_BYTES,p->feature,p->site,p->length,0,0,0,owner_mask(p->feature));
            return -1;
        }
    }
    /* Another feature must not overwrite a verified dependency. A shared
       hook requires one owner/dispatcher, even if its original bytes agree. */
    for (i = 0; i < plan_count; i++)
    {
        p = &plan[i];
        for (j = 0; j < verified_count; j++)
        {
            v = &verified[j];
            if(!v->original_only && v->feature!=p->feature && ranges_overlap(p->site,p->length,v->site,v->length)){
                /* The writer owns its verified replacement. Reject the
                   dependent consumer, not the unrelated valid writer. */
                plan_error(PLAN_DEPENDENCY_CONFLICT,p->feature,p->site,p->length,v->feature,v->site,v->length,
                           owner_mask(v->feature));return -1;
            }
        }
    }
    plan_error(PLAN_OK,0,0,0,0,0,0,0);
    return 1;
}
PSU_PLAN_LINKAGE int commit_plan(void)
{
    u32 i,j,n;
    PlannedPatch* p;
    if(plan_validate()!=1)return -1;
    for (i = 0; i < plan_count; i++)
    {
        p = &plan[i];
        failed_feature = p->feature;
        for (j = 0; j < p->length; j += n)
        {
            n = 4096 - ((p->site + j) & 4095);
            if (n > p->length - j)
                n = p->length - j;
            if (!write_patch(p->site + j, p->replacement + j, n)){
                int restored=rollback_patches();
                plan_error(restored?PLAN_WRITE_ROLLED_BACK:PLAN_ROLLBACK_INCOMPLETE,p->feature,p->site+j,n,
                           0,0,0,restored?owner_mask(p->feature):0);
                return restored?-2:-3;
            }
        }
    }
    journal_count = 0;
    failed_feature = 0;
    return 1;
}

PSU_PLAN_LINKAGE void plan_set_image(u32 base, u32 size)
{
    image_base = base;
    image_size = size;
}
PSU_PLAN_LINKAGE void plan_select_owner(u32 feature)
{
    plan_feature = feature;
    /* An earlier owner's successful preparation may have probed alternate
       signatures. Never attribute its provisional diagnostic to this owner. */
    plan_error(PLAN_OK,feature,0,0,0,0,0,0);
}
PSU_PLAN_LINKAGE void plan_note_failure(u32 address)
{
    if(plan_diag.kind==PLAN_OK)
        plan_error(PLAN_PREPARE_FAILED,plan_feature,address,0,0,0,0,owner_mask(plan_feature));
}
PSU_PLAN_LINKAGE u32 plan_failure_address(void)
{
    return failed_address;
}
PSU_PLAN_LINKAGE u32 plan_write_count(void)
{
    return plan_count;
}
PSU_PLAN_LINKAGE u32 plan_verified_count(void)
{
    return verified_count;
}
PSU_PLAN_LINKAGE u32 plan_span_limit(void)
{
    return PATCH_MAX_BYTES;
}
PSU_PLAN_LINKAGE u32 plan_failed_owner(void)
{
    return failed_feature;
}
PSU_PLAN_LINKAGE u32 plan_conflict_owner(void)
{
    return conflict_feature;
}
