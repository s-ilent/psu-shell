#include "core/graphics_live.h"
/* One owner for all graphics native sites, including former precision/AF claims. */
#include "native_quality_install.inc"
#include "object_effect_capacity.inc"
static int prepare_graphics(void)
{
    typedef struct
    {
        u32 site;
        void* target;
        u8 guard[18];
    } GPEntry;
    static const GPEntry sites[] = {
#define GD_SITE(address, fn, ...) {address, (void*)fn, {__VA_ARGS__}},
#include "../profiles/aoti_graphics_sites.inc"
#undef GD_SITE
    };
    static const u8 end1[] = {0xe8, 0xe4, 0x3f, 0x02, 0x00}, end2[] = {0xe8, 0x6e, 0x3f, 0x02, 0x00};
    static const u8 bucket[] = {0x50, 0xeb, 0x02, 0x6a, 0x00, 0xff, 0x56, 0x10, 0x83,
                                0xc4, 0x04, 0x8b, 0x76, 0x08, 0x85, 0xf6, 0x75, 0xd1};
    u32 i, scene = feature_enabled(FEATURE_SCENE_PRECISION), ms = feature_enabled(FEATURE_SCENE_MSAA),
           bloom = feature_enabled(FEATURE_BLOOM), capture = feature_enabled(FEATURE_GRAPHICS_CAPTURE),
           mesh = feature_enabled(FEATURE_MESH_FILTER) || feature_enabled(FEATURE_CUTOUT_AA) ||
                  feature_enabled(FEATURE_PER_PIXEL) || capture;
    u32 live = feature_enabled(FEATURE_LIVE_AO), soft = feature_enabled(FEATURE_SOFT_PARTICLES),
        grade = feature_enabled(FEATURE_DISPLAY_GRADE), geometry = capture || live || soft;
    u32 font = feature_enabled(FEATURE_SDF_FONT);
    if (feature_enabled(FEATURE_EXTENDED_DETAIL) && !prepare_native_detail(graphics_distance_scale, graphics_dof_scale))
        return -1;
    if (feature_enabled(FEATURE_OBJECT_EFFECT_CAPACITY) &&
        !prepare_object_effect_capacity(graphics_object_effect_capacity))
        return -1;
    if (feature_enabled(FEATURE_EXTENDED_LOD) &&
        !prepare_native_lod(graphics_high_detail_limit, graphics_low_detail_limit, graphics_model_capacity))
        return -1;
    /* Prepare dormant effect hooks without enabling their policies. Capture
       allocation flag edits and native precision remain explicit opt-ins. */
    if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
        ms = bloom = mesh = live = geometry = grade = font = 1;
    if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
    {
        static const struct
        {
            u32 va, n;
            u8 bytes[32];
        } native_distance[] = {
#define NG_SITE(a, n, ...) {a, n, {__VA_ARGS__}},
#include "../profiles/aoti_native_distance.inc"
#undef NG_SITE
        };
        for (i = 0; i < COUNT(native_distance); i++)
            if (!match(native_distance[i].va, native_distance[i].bytes, native_distance[i].n))
                return -1;
    }
    if(feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)){
        static const struct {u32 site,n;u8 sig[32];} shadow_identity[]={
            {0x5d0311u,30,{0x8b,0x07,0x6a,0x00,0x68,0x00,0xe9,0xd5,0x00,0x6a,0x00,0x56,0x6a,0x01,0x6a,0x01,0x68,0x00,0x04,0x00,0x00,0x68,0x00,0x04,0x00,0x00,0x57,0xff,0x50,0x5c}},
            {0x5d036au,27,{0xa1,0x00,0xe9,0xd5,0x00,0x85,0xc0,0x74,0x12,0x8b,0x08,0x68,0xfc,0xe8,0xd5,0x00,0x6a,0x00,0x50,0xa3,0x40,0xda,0xd5,0x00,0xff,0x51,0x48}},
            {0x5d0390u,30,{0xa1,0x00,0xe9,0xd5,0x00,0x56,0x33,0xf6,0x3b,0xc6,0x89,0x35,0x40,0xda,0xd5,0x00,0x74,0x0c,0x8b,0x08,0x50,0xff,0x51,0x08,0x89,0x35,0x00,0xe9,0xd5,0x00}},
            {0x4fd177u,17,{0xa1,0x40,0xda,0xd5,0x00,0x3b,0xc3,0x74,0x16,0x50,0x6a,0x03,0xe8,0xd8,0x2e,0x22,0x00}},
            {0x4fe39du,17,{0xa1,0x40,0xda,0xd5,0x00,0x85,0xc0,0x74,0x16,0x50,0x6a,0x03,0xe8,0xb2,0x1c,0x22,0x00}},
        };
        for(i=0;i<COUNT(shadow_identity);i++)if(!match(shadow_identity[i].site,shadow_identity[i].sig,shadow_identity[i].n))return -1;
        static const u8 load_ex[]={0xff,0x25,0x58,0x34,0x85,0x00},load[]={0xff,0x25,0x54,0x34,0x85,0x00};
        if(!match(0x73f130u,load_ex,6)||!match(0x73f136u,load,6)||!check_call(0x71eeacu,0x73f130u)||!check_call(0x71f0c1u,0x73f130u)||!check_call(0x71f0eeu,0x73f136u)||!patch_call(0x71eeacu,(u32)fw_load_texture_ex)||!patch_call(0x71f0c1u,(u32)fw_load_texture_ex)||!patch_call(0x71f0eeu,(u32)fw_load_texture))return -1;
    }
    if (font)
    {
        /* Identity reads in PSUSDF2: guard original pointer publication, board mapping,
         * cache record semantics and archive row layout before using them. */
        static const struct
        {
            u32 va, n;
            u8 bytes[32];
        } font_identity[] = {
            {0x4b623bu, 5, {0xa3, 0xa8, 0xd0, 0xd5, 0x00}},
            {0x4b7761u, 12, {0xc7, 0x06, 0xf0, 0xef, 0x8a, 0x00, 0xc7, 0x07, 0xc0, 0xef, 0x8a, 0x00}},
            {0x4b68cdu, 15, {0x8b, 0x51, 0x04, 0x8d, 0x04, 0x7f, 0xc1, 0xe0, 0x05, 0x8b, 0x4c, 0x10, 0x20, 0x03, 0xc2}},
            {0x4b71f2u, 30, {0x8b, 0x87, 0xa0, 0x01, 0x00, 0x00, 0x0f, 0xb6, 0x56, 0x38, 0x0f, 0xaf, 0xc5, 0x03, 0xc2,
                             0x66, 0x8b, 0x56, 0x34, 0x8d, 0x04, 0x40, 0x66, 0x3b, 0x94, 0x87, 0xa8, 0x01, 0x00, 0x00}},
            {0x4b9150u, 5, {0xa3, 0x90, 0x13, 0xd5, 0x00}},
            {0x4b9166u, 5, {0xa3, 0x8c, 0x13, 0xd5, 0x00}},
            {0x4b9179u, 6, {0x89, 0x0d, 0x88, 0x13, 0xd5, 0x00}},
            {0x4b9112u,
             18,
             {0x88, 0x98, 0xaa, 0x01, 0x00, 0x00, 0x66, 0x89, 0x88, 0xa8, 0x01, 0x00, 0x00, 0x89, 0x90, 0xac, 0x01,
              0x00}},
            {0x4b9090u, 20, {0x8b, 0x96, 0xec, 0x1e, 0x00, 0x00, 0x81, 0xe2, 0x03, 0x00,
                             0x00, 0x80, 0xc7, 0x44, 0x24, 0x14, 0x10, 0x00, 0x00, 0x00}},
        };
        for (i = 0; i < COUNT(font_identity); i++)
            if (!match(font_identity[i].va, font_identity[i].bytes, font_identity[i].n))
                return -1;
        static const struct
        {
            u32 site, before, length;
            void* target;
            u8 guard[20];
        } font_sites[] = {
#define FS_SITE(a, fn, b, n, ...) {a, b, n, (void*)fn, {__VA_ARGS__}},
#include "../profiles/aoti_font_sdf.inc"
#undef FS_SITE
        };
        for (i = 0; i < COUNT(font_sites); i++)
            if (!match(font_sites[i].site - font_sites[i].before, font_sites[i].guard,
                       font_sites[i].before + font_sites[i].length) ||
                !stage_render_call(font_sites[i].site, font_sites[i].guard + font_sites[i].before, font_sites[i].length,
                                   0, (u32)font_sites[i].target))
                return -1;
    }
    if (live || capture)
    {
        static const struct
        {
            u32 site;
            void* target;
            u32 length;
            u8 guard[9];
        } upload_mirrors[] = {
#define GU_SITE(address, fn, n, ...) {address, (void*)fn, n, {__VA_ARGS__}},
#include "../profiles/aoti_upload_mirror.inc"
#undef GU_SITE
        };
        for (i = 0; i < COUNT(upload_mirrors); i++)
            if (!stage_render_call(upload_mirrors[i].site, upload_mirrors[i].guard, upload_mirrors[i].length, 0,
                                   (u32)upload_mirrors[i].target))
                return -1;
    }
    if (capture || feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
    {
        /* Candidate character lighting and ID view, no capture allocation edits. */
        static const struct
        {
            u32 site;
            void* target;
            u32 native;
        } material_calls[] = {
#define MT_SITE(a, fn, t) {a, (void*)fn, t},
#include "../profiles/aoti_material_probe.inc"
#undef MT_SITE
        };
        static const u8 mt_lock_sig[] = {0x6a, 0x00, 0x50, 0xff, 0x51, 0x4c},
                        mt_unlock_sig[] = {0x6a, 0x00, 0x53, 0xff, 0x51, 0x50},
                        mt_copy_sig[] = {0xf3, 0xa5, 0x8b, 0xc8, 0x83, 0xe1, 0x03, 0xf3, 0xa4};
        for (i = 0; i < COUNT(material_calls); i++)
            if (!check_call(material_calls[i].site, material_calls[i].native) ||
                !patch_call(material_calls[i].site, (u32)material_calls[i].target))
                return -1;
        if (!match(0x5cc76fu, mt_copy_sig, 9) ||
            !stage_render_call(0x5cc76fu, mt_copy_sig, 9, 0, (u32)hook_mt_upload_copy))
            return -1;
        if (!match(0x5cc734u, mt_lock_sig, 6) || !stage_render_call(0x5cc734u, mt_lock_sig, 6, 0, (u32)hook_mt_lock) ||
            !match(0x5cc783u, mt_unlock_sig, 6) ||
            !stage_render_call(0x5cc783u, mt_unlock_sig, 6, 0, (u32)hook_mt_unlock))
            return -1;
    }
    if (capture)
    {
        static const struct
        {
            u32 site, length;
            u8 guard[32];
        } uploads[] = {
#define GP_READABLE(address, length, ...) {address, length, {__VA_ARGS__}},
#include "../profiles/aoti_readable_buffers.inc"
#undef GP_READABLE
        };
        for (i = 0; i < COUNT(uploads); i++)
        {
            const u8* g = uploads[i].guard;
            u8 bytes[5] = {0x68, (u8)(g[1] & ~8u), g[2], g[3], g[4]};
            if (!match(uploads[i].site, g, uploads[i].length) || !stage_patch(uploads[i].site, bytes, 5))
                return -1;
        }
    }
    if (scene)
    {
        static const u8 setup[] = PSU_SCENE_CREATE_SETUP_SIG, args[] = PSU_SCENE_CREATE_ARGS_SIG,
                        create[] = PSU_SCENE_CREATE_SIG, full[] = PSU_SCENE_FULL_CALL_SIG,
                        half[] = PSU_SCENE_HALF_ARGS_SIG, loop[] = PSU_SCENE_LOOP_END_SIG,
                        init[] = PSU_SCENE_INIT_ARGS_SIG, state[] = PSU_SCENE_INIT_STATE_SIG,
                        cont[] = PSU_SCENE_INIT_CONTINUE_SIG;
        if (!match(PSU_SCENE_CREATE_SETUP_SITE, setup, COUNT(setup)) ||
            !match(PSU_SCENE_CREATE_ARGS_SITE, args, COUNT(args)) ||
            !match(PSU_SCENE_CREATE_SITE, create, COUNT(create)) ||
            !match(PSU_SCENE_FULL_CALL_SITE, full, COUNT(full)) ||
            !match(PSU_SCENE_HALF_ARGS_SITE, half, COUNT(half)) || !match(PSU_SCENE_LOOP_END_SITE, loop, COUNT(loop)) ||
            !match(PSU_SCENE_INIT_ARGS_SITE, init, COUNT(init)) ||
            !match(PSU_SCENE_INIT_STATE_SITE, state, COUNT(state)) ||
            !match(PSU_SCENE_INIT_CONTINUE_SITE, cont, COUNT(cont)) ||
            !patch_call(PSU_SCENE_CREATE_SITE, (u32)hook_scene_precision_create))
            return -1;
    }
    for (i = 0; i < COUNT(sites); i++)
    {
        const GPEntry* q = &sites[i];
        void* target = q->target;
        int needed = capture || (font && q->site == 0x71d582u);
        if (q->target == (void*)gd_idx)
            needed |= mesh || geometry;
        if (q->target == (void*)gd_target) {
            needed |= geometry || ms || ((grade || geometry) && q->site == 0x49dc1au) ||
                      (scene && (q->site == 0x49b497u || q->site == 0x49b540u));
#if PSU_BLOOM_OPTICAL
            if(bloom) needed |= q->site==0x49e218u || q->site==0x49e2d1u ||
                                 q->site==0x49e4deu || q->site==0x49e4f4u;
#endif
        }
        if (q->target == (void*)gd_clear)
            needed |= geometry || ms;
        if (q->target == (void*)gd_depth || q->target == (void*)gd_idx_up_barrier ||
            q->target == (void*)gd_up_barrier || q->target == (void*)gd_draw_barrier || q->target == (void*)gd_clear_barrier)
            needed |= geometry;
        if (geometry && !needed) {
            if (q->target == (void*)gd_up) { target = (void*)gd_up_barrier; needed = 1; }
            else if (q->target == (void*)gd_draw) { target = (void*)gd_draw_barrier; needed = 1; }
        }
        if (geometry && (q->target == (void*)gd_create_vs || q->target == (void*)gd_create_ps))
            needed = 1;
        if (needed &&
            (!match(q->site - 12, q->guard, 18) || !stage_render_call(q->site, q->guard + 12, 6, 0, (u32)target)))
            return -1;
    }
    if (ms && (!match(0x4774e7u, end1, 5) || !match(0x47755du, end2, 5) || !patch_call(0x4774e7u, (u32)gd_scene_end) ||
               !patch_call(0x47755du, (u32)gd_scene_end)))
        return -1;
    if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
    {
        static const u8 dof_wrapper[] = {0x56,0x8b,0x74,0x24,0x08,0xf6,0x46,0x09,0x01,0x74,0x0b,0x8b,0x06,0x8b,0xce,0xff,0x50,0x0c,0x80,0x66,0x09,0xfe,0xf6,0x46,0x09,0x04,0x75,0x08,0x8b,0x16,0x8b,0xce,0x5e,0xff,0x62,0x10,0x5e,0xc3};
        static const u8 dof_slot[] = {0x80,0xd9,0x49,0x00};
        static const u8 dof_prologue[] = {0xa0,0xec,0xcf,0xd5,0x00,0x81,0xec,0x28,0x01,0x00,0x00,0xa8,0x01,0x57,0x74,0x0b};
        /* The UI owner hooks the wrapper tail at 0x5541AC (8 bytes). When UI
           is enabled, its verified patch occupies those bytes, so claim the
           tail only when UI is disabled; when enabled, UI's own prepare step
           verifies that tail. */
        if (!match(0x554190u,dof_wrapper,28) ||
            (!feature_enabled(FEATURE_UI) && !match(0x5541acu,dof_wrapper+28,8)) ||
            !match(0x5541b4u,dof_wrapper+36,COUNT(dof_wrapper)-36) ||
            !match(0x8ad768u,dof_slot,COUNT(dof_slot)) ||
            !match(0x49d980u,dof_prologue,COUNT(dof_prologue))) return -1;
    }
    if ((geometry || grade || bloom || feature_enabled(FEATURE_PER_PIXEL)) &&
        (!match(0x553ce5u, bucket, COUNT(bucket)) || !stage_render_call(0x553ceau, bucket + 5, 6, 0, (u32)gr_dispatch)))
        return -1;
    return 1;
}
