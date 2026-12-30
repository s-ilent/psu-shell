#ifdef HOST_TEST
#include "modules/highfps/post_owner.h"
#endif
#include "modules/highfps/signature_span.h"
/* The shared render and timing owners are prerequisites, never duplicated. */
static int b_stage_jump(u32 site, const u8* expected, u32 target)
{
    u8 b[5];
    if (!match(site, expected, 5))
        return 0;
    b[0] = 0xe9;
    encode_u32(b + 1, target - site - 5);
    return stage_patch(site, b, 5);
}
static int b_stage_call(u32 site, u32 original, u32 hook)
{
    return check_call(site, original) && patch_call(site, hook);
}
static int prepare_highfps(void)
{
    static const u8 group[] = PSU_B_GROUP_SIG, lock[] = PSU_B_LOCK_SIG, reset[] = PSU_B_RESET_SIG,
                    produce[] = PSU_B_LOD_PRODUCE_SIG, consume[] = PSU_B_LOD_CONSUME_SIG,
                    advance[] = PSU_B_LOD_ADVANCE_SIG, hide[] = PSU_B_LOD_HIDE_SIG, show[] = PSU_B_LOD_SHOW_SIG,
                    palette[] = PSU_B_LOD_PALETTE_SIG, body[] = PSU_B_LOD_PALETTE_BODY_SIG;
    u8 font[5];
    font[0] = 0xe9;
    encode_u32(font + 1, PSU_B_FONT - PSU_B_FONT_SITE - 5);
    if (!feature_enabled(FEATURE_RENDER) || !feature_enabled(FEATURE_TIMING))
        return -1;
    if (!check_call(PSU_B_BEGIN_SITE, PSU_B_BEGIN) || !check_call(PSU_B_TARGETS_SITE, PSU_B_TARGETS) ||
        (!b_graphics_owns_post() && !check_call(PSU_B_POST_SITE, PSU_B_POST)) ||
        !check_call(PSU_B_PRESENT_SITE, PSU_B_PRESENT) || !check_call(PSU_B_RESET_SITE, PSU_B_RESET) ||
        !b_match_dependency(PSU_B_RESET, reset, COUNT(reset)) ||
        !b_match_dependency(PSU_B_LOD_PRODUCE, produce, COUNT(produce)) ||
        !b_match_dependency(PSU_B_LOD_CONSUME, consume, COUNT(consume)) ||
        !b_match_dependency(PSU_B_LOD_ADVANCE, advance, COUNT(advance)) ||
        !b_match_dependency(PSU_B_LOD_HIDE, hide, COUNT(hide)) ||
        !b_match_dependency(PSU_B_LOD_SHOW, show, COUNT(show)) ||
        !b_match_dependency(PSU_B_LOD_PALETTE, palette, COUNT(palette)) ||
        !b_match_dependency(PSU_B_LOD_PALETTE_BODY, body, COUNT(body)))
        return -1;
    {
        static const u8 sig[] = PSU_B_FRAME_SIG;
        if (!b_match_dependency(PSU_B_FRAME, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PACE_SIG;
        if (!b_match_dependency(PSU_B_PACE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAMERA_SIG;
        if (!b_match_dependency(PSU_B_CAMERA, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_DRAW_A_SIG;
        if (!b_match_dependency(PSU_B_DRAW_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_DRAW_B_SIG;
        if (!b_match_dependency(PSU_B_DRAW_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_FONT_SIG;
        if (!b_match_dependency(PSU_B_FONT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_BEGIN_SIG;
        if (!b_match_dependency(PSU_B_BEGIN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_TARGETS_SIG;
        if (!b_match_dependency(PSU_B_TARGETS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_POST_SIG;
        if (!b_match_dependency(PSU_B_POST, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PRESENT_SIG;
        if (!b_match_dependency(PSU_B_PRESENT, sig, COUNT(sig)))
            return -1;
    }
    /* Install all verified B paths once. The game-thread owner gates their
       effects at runtime; no secondary opt-in for in-game controls. */
    {
        {
            static const u8 sig[] = PSU_B_MODEL_PALETTE_A_SIG;
            if (!b_match_dependency(PSU_B_MODEL_PALETTE_A, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_PALETTE_B_SIG;
            if (!b_match_dependency(PSU_B_MODEL_PALETTE_B, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_RIGID_A_SIG;
            if (!b_match_dependency(PSU_B_MODEL_RIGID_A, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_RIGID_B_SIG;
            if (!b_match_dependency(PSU_B_MODEL_RIGID_B, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_COUNT_SIG;
            if (!b_match_dependency(PSU_B_MODEL_COUNT, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_INDEX_SIG;
            if (!b_match_dependency(PSU_B_MODEL_INDEX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_STRIDE_SIG;
            if (!b_match_dependency(PSU_B_MODEL_STRIDE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MODEL_RIGID_OFFSET_SIG;
            if (!b_match_dependency(PSU_B_MODEL_RIGID_OFFSET, sig, COUNT(sig)))
                return -1;
        }
        if (!b_stage_call(PSU_B_MODEL_PALETTE_A_SITE, PSU_B_MODEL_PALETTE_A, (u32)hook_highfps_model_palette_a))
            return -1;
        if (!b_stage_call(PSU_B_MODEL_PALETTE_B_SITE, PSU_B_MODEL_PALETTE_B, (u32)hook_highfps_model_palette_b))
            return -1;
        if (!b_stage_call(PSU_B_MODEL_RIGID_A_SITE, PSU_B_MODEL_RIGID_A, (u32)hook_highfps_model_rigid_a))
            return -1;
        if (!b_stage_call(PSU_B_MODEL_RIGID_B_SITE, PSU_B_MODEL_RIGID_B, (u32)hook_highfps_model_rigid_b))
            return -1;
    }
    {
        {
            static const u8 sig[] = PSU_B_MOTION_EVAL_SIG;
            if (!b_match_dependency(PSU_B_MOTION_EVAL, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_WORK_SIG;
            if (!b_match_dependency(PSU_B_MOTION_WORK, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_NODE_SIG;
            if (!b_match_dependency(PSU_B_MOTION_NODE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_BUILD_SIG;
            if (!b_match_dependency(PSU_B_MOTION_BUILD, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_ALT_SIG;
            if (!b_match_dependency(PSU_B_MOTION_ALT, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_PALETTE_SIG;
            if (!b_match_dependency(PSU_B_MOTION_PALETTE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_CALLBACK_SIG;
            if (!b_match_dependency(PSU_B_MOTION_CALLBACK, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_B_MOTION_TIME_SIG;
            if (!b_match_dependency(PSU_B_MOTION_TIME, sig, COUNT(sig)))
                return -1;
        }
        if (!b_stage_call(PSU_B_MOTION_EVAL_SITE, PSU_B_MOTION_EVAL, (u32)hook_highfps_motion_eval))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_WORK_SITE, PSU_B_MOTION_WORK, (u32)hook_highfps_motion_work))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_NODE_A_SITE, PSU_B_MOTION_NODE, (u32)hook_highfps_motion_node))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_NODE_B_SITE, PSU_B_MOTION_NODE, (u32)hook_highfps_motion_node))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_NODE_C_SITE, PSU_B_MOTION_NODE, (u32)hook_highfps_motion_node))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_NODE_D_SITE, PSU_B_MOTION_NODE, (u32)hook_highfps_motion_node))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_BUILD_SITE, PSU_B_MOTION_BUILD, (u32)hook_highfps_motion_build))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_ALT_SITE, PSU_B_MOTION_ALT, (u32)hook_highfps_motion_alt))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_PALETTE_A_SITE, PSU_B_MOTION_PALETTE, (u32)hook_highfps_motion_palette))
            return -1;
        if (!b_stage_call(PSU_B_MOTION_PALETTE_B_SITE, PSU_B_MOTION_PALETTE, (u32)hook_highfps_motion_palette))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_PRODUCER_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_PRODUCER, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_ARGS_A_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_ARGS_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_ARGS_B_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_ARGS_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_POSITION_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_POSITION, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_RET_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_RET, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_COPY_A_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_COPY_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_COPY_B_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_COPY_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_ACTOR_COPY_C_SIG;
        if (!b_match_dependency(PSU_B_LOD_ACTOR_COPY_C, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_WORLD_TRANS_A_SIG;
        if (!b_match_dependency(PSU_B_LOD_WORLD_TRANS_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_WORLD_TRANS_B_SIG;
        if (!b_match_dependency(PSU_B_LOD_WORLD_TRANS_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_LOD_WORLD_MULT_SIG;
        if (!b_match_dependency(PSU_B_LOD_WORLD_MULT, sig, COUNT(sig)))
            return -1;
    }
    if (!b_stage_call(PSU_B_LOD_ACTOR_SITE, PSU_B_LOD_ACTOR_PRODUCER, (u32)hook_highfps_lod_actor))
        return -1;
    {
        static const u8 sig[] = PSU_B_MATERIAL_TEXTURE_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_TEXTURE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_ARGS_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_UV_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_UV, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_STAGE_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_STAGE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_CONTEXT_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_CONTEXT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_MODE_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_MODE, sig, COUNT(sig)))
            return -1;
    }
    if (!b_stage_call(PSU_B_MATERIAL_SITE, PSU_B_MATERIAL_TEXTURE, (u32)hook_highfps_material))
        return -1;
    {
        static const u8 sig[] = PSU_B_PARTICLE_DRAW_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_DRAW, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_GATE_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_GATE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_RETURN_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_RETURN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_A_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_A_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_B_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_B_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_C_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_C_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_D_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_D_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_E_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_E_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_F_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_F_ARGS, sig, COUNT(sig)))
            return -1;
    }
    if (!b_stage_call(PSU_B_PARTICLE_A_SITE, PSU_B_PARTICLE_DRAW, (u32)hook_highfps_particle))
        return -1;
    if (!b_stage_call(PSU_B_PARTICLE_B_SITE, PSU_B_PARTICLE_DRAW, (u32)hook_highfps_particle))
        return -1;
    if (!b_stage_call(PSU_B_PARTICLE_C_SITE, PSU_B_PARTICLE_DRAW, (u32)hook_highfps_particle))
        return -1;
    if (!b_stage_call(PSU_B_PARTICLE_D_SITE, PSU_B_PARTICLE_DRAW, (u32)hook_highfps_particle))
        return -1;
    if (!b_stage_call(PSU_B_PARTICLE_E_SITE, PSU_B_PARTICLE_DRAW, (u32)hook_highfps_particle))
        return -1;
    if (!b_stage_call(PSU_B_PARTICLE_F_SITE, PSU_B_PARTICLE_DRAW, (u32)hook_highfps_particle))
        return -1;
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_SUBMIT_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_SUBMIT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_MODE_A_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_MODE_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_COPY_A_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_COPY_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_MODE_B_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_MODE_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_COPY_B_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_COPY_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_TABLE_A_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_TABLE_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_TABLE_B_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_TABLE_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_CLOCK_ADVANCE_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_CLOCK_ADVANCE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_CALLBACK_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_CALLBACK, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_MODE_SET_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_MODE_SET, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_STATE_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_STATE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_TABLE_C_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_TABLE_C, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_TABLE_D_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_TABLE_D, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_FORMAT_C_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_FORMAT_C, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_COPY_C_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_COPY_C, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_UV_C_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_UV_C, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_FORMAT_D_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_FORMAT_D, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_COPY_D_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_COPY_D, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_UV_D_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_UV_D, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_VERTEX_STATE_D_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_VERTEX_STATE_D, sig, COUNT(sig)))
            return -1;
    }
    if (!b_stage_call(PSU_B_PARTICLE_VERTEX_SITE, PSU_B_PARTICLE_VERTEX_SUBMIT, (u32)hook_highfps_particle_vertices))
        return -1;
    {
        static const u8 sig[] = PSU_B_PARTICLE_UPDATE_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_UPDATE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_UPDATE_ARGS_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_UPDATE_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_PARTICLE_UPDATE_RESET_SIG;
        if (!b_match_dependency(PSU_B_PARTICLE_UPDATE_RESET, sig, COUNT(sig)))
            return -1;
    }
    if (!b_stage_call(PSU_B_PARTICLE_UPDATE_SITE, PSU_B_PARTICLE_UPDATE, (u32)hook_highfps_particle_update))
        return -1;
    {
        static const u8 sig[] = PSU_B_MATERIAL_EVAL_ARGS_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_EVAL_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_EVAL_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_EVAL, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_COPY_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_COPY, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_COPY_PAYLOAD_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_COPY_PAYLOAD, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_TRACKS_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_TRACKS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_TRACK_DISPATCH_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_TRACK_DISPATCH, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_TRACK_FIND_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_TRACK_FIND, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_UV_TRACK_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_UV_TRACK, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_UV_PAIR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_UV_PAIR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_UV_SCALAR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_UV_SCALAR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_SCALAR_LINEAR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_SCALAR_LINEAR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_PAIR_LINEAR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_PAIR_LINEAR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_TIME_MAP_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_TIME_MAP, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_STEP_SCALAR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_STEP_SCALAR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_STEP_PAIR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_STEP_PAIR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_HERMITE_SCALAR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_HERMITE_SCALAR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_UV_SCALAR_TABLE_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_UV_SCALAR_TABLE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_COLOR_RGB_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_COLOR_RGB, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_COLOR_ALPHA_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_COLOR_ALPHA, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_HERMITE_CONSTANT_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_HERMITE_CONSTANT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_SCALAR_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_SCALAR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_VALUE_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_VALUE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_SOLVER_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_SOLVER, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_NEWTON_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_NEWTON, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_STOP_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_STOP, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_DISPATCH_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_DISPATCH, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_CONST_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_CONST, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_EPS_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_EPS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_MATERIAL_BEZIER_DELTA_SIG;
        if (!b_match_dependency(PSU_B_MATERIAL_BEZIER_DELTA, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_ORD_DRAW_PAIR_SIG;
        if (!b_match_dependency(PSU_B_ORD_DRAW_PAIR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_ORD_TICK_ADVANCE_SIG;
        if (!b_match_dependency(PSU_B_ORD_TICK_ADVANCE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_ORD_FRAME_MAINT_SIG;
        if (!b_match_dependency(PSU_B_ORD_FRAME_MAINT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_VIEW_SET_SIG;
        if (!b_match_dependency(PSU_B_CAM_VIEW_SET, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_PROJ_SET_SIG;
        if (!b_match_dependency(PSU_B_CAM_PROJ_SET, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_LIGHT_REFRESH_SIG;
        if (!b_match_dependency(PSU_B_CAM_LIGHT_REFRESH, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_LIGHT_TAIL_SIG;
        if (!b_match_dependency(PSU_B_CAM_LIGHT_TAIL, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_LIGHT_LOOP_SIG;
        if (!b_match_dependency(PSU_B_CAM_LIGHT_LOOP, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_DIRTY_SIG;
        if (!b_match_dependency(PSU_B_CAM_DIRTY, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_GROUP4_SIG;
        if (!b_match_dependency(PSU_B_CAM_GROUP4, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_DRAW_RETURN_SIG;
        if (!b_match_dependency(PSU_B_CAM_DRAW_RETURN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_COPY_SIG;
        if (!b_match_dependency(PSU_B_CAM_COPY, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CAM_DEVICE_SIG;
        if (!b_match_dependency(PSU_B_CAM_DEVICE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 view[] = PSU_B_CAM_VIEW_SET_SIG, proj[] = PSU_B_CAM_PROJ_SET_SIG;
        if (!b_stage_jump(PSU_B_CAM_VIEW_SET, view, (u32)hook_highfps_view_set) ||
            !b_stage_jump(PSU_B_CAM_PROJ_SET, proj, (u32)hook_highfps_proj_set))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_EVAL_ARGS_SIG;
        if (!b_match_dependency(PSU_B_CSD_EVAL_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_EVAL_SIG;
        if (!b_match_dependency(PSU_B_CSD_EVAL, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CLOCK_SIG;
        if (!b_match_dependency(PSU_B_CSD_CLOCK, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CLOCK_JOIN_SIG;
        if (!b_match_dependency(PSU_B_CSD_CLOCK_JOIN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_DRAW_ARGS_SIG;
        if (!b_match_dependency(PSU_B_CSD_DRAW_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_DRAW_SIG;
        if (!b_match_dependency(PSU_B_CSD_DRAW, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CHANNEL_ARGS_SIG;
        if (!b_match_dependency(PSU_B_CSD_CHANNEL_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CHANNEL_SIG;
        if (!b_match_dependency(PSU_B_CSD_CHANNEL, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SCENE_VTABLE_SIG;
        if (!b_match_dependency(PSU_B_CSD_SCENE_VTABLE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_DELTA_SIG;
        if (!b_match_dependency(PSU_B_CSD_DELTA, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_EVAL_RET_SIG;
        if (!b_match_dependency(PSU_B_CSD_EVAL_RET, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CHANNEL_RET_SIG;
        if (!b_match_dependency(PSU_B_CSD_CHANNEL_RET, sig, COUNT(sig)))
            return -1;
    }
    {
        u8 jump[6] = {0xe9, 0, 0, 0, 0, 0x90};
        encode_u32(jump + 1, (u32)hook_highfps_csd_join - PSU_B_CSD_CLOCK_JOIN - 5);
        if (!stage_patch(PSU_B_CSD_CLOCK_JOIN, jump, 6))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_ARGS_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_ARGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_DERIVE_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_DERIVE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_FLAGS_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_FLAGS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_OVERRIDE_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_OVERRIDE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_MASK_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_MASK, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_PARENT_SIG;
        if (!b_match_dependency(PSU_B_CSD_PARENT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CURRENT_SIG;
        if (!b_match_dependency(PSU_B_CSD_CURRENT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SELF_PARENT_SIG;
        if (!b_match_dependency(PSU_B_CSD_SELF_PARENT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_GROUP_SIG;
        if (!b_match_dependency(PSU_B_CSD_GROUP, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_GROUP_CAST_SIG;
        if (!b_match_dependency(PSU_B_CSD_GROUP_CAST, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_GROUP_LIST_SIG;
        if (!b_match_dependency(PSU_B_CSD_GROUP_LIST, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_MOTION_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_MOTION, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CAST_NO_MOTION_SIG;
        if (!b_match_dependency(PSU_B_CSD_CAST_NO_MOTION, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CANVAS_DIM_SIG;
        if (!b_match_dependency(PSU_B_CSD_CANVAS_DIM, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CANVAS_ASPECT_SIG;
        if (!b_match_dependency(PSU_B_CSD_CANVAS_ASPECT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_CANVAS_ORIGIN_SIG;
        if (!b_match_dependency(PSU_B_CSD_CANVAS_ORIGIN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SUBMIT_TEXTURED_SIG;
        if (!b_match_dependency(PSU_B_CSD_SUBMIT_TEXTURED, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SUBMIT_PLAIN_SIG;
        if (!b_match_dependency(PSU_B_CSD_SUBMIT_PLAIN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SUBMIT_MULTI_SIG;
        if (!b_match_dependency(PSU_B_CSD_SUBMIT_MULTI, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SUBMIT_COMPACT_SIG;
        if (!b_match_dependency(PSU_B_CSD_SUBMIT_COMPACT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_INIT_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_INIT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_SLOT_A_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_SLOT_A, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_SLOT_B_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_SLOT_B, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_GET_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_GET, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_SUBMIT_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_SUBMIT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_SUBMIT_TAIL_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_SUBMIT_TAIL, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_RENDERER_FORMAT_SIG;
        if (!b_match_dependency(PSU_B_CSD_RENDERER_FORMAT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_COPY_COMPACT_SIG;
        if (!b_match_dependency(PSU_B_CSD_COPY_COMPACT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_COPY_EXTENDED_SIG;
        if (!b_match_dependency(PSU_B_CSD_COPY_EXTENDED, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_LOCKED_COMPACT_SIG;
        if (!b_match_dependency(PSU_B_CSD_LOCKED_COMPACT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_LOCKED_EXTENDED_SIG;
        if (!b_match_dependency(PSU_B_CSD_LOCKED_EXTENDED, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SUBMIT_UP_SIG;
        if (!b_match_dependency(PSU_B_CSD_SUBMIT_UP, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_SUBMIT_VB_SIG;
        if (!b_match_dependency(PSU_B_CSD_SUBMIT_VB, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_COMPACT_SOURCE_SIG;
        if (!b_match_dependency(PSU_B_CSD_COMPACT_SOURCE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_TEXTURED_SOURCE_SIG;
        if (!b_match_dependency(PSU_B_CSD_TEXTURED_SOURCE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_PLAIN_SOURCE_SIG;
        if (!b_match_dependency(PSU_B_CSD_PLAIN_SOURCE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_MULTI_SOURCE_SIG;
        if (!b_match_dependency(PSU_B_CSD_MULTI_SOURCE, sig, COUNT(sig)))
            return -1;
    }
    {
        u8 jump[6] = {0xe9, 0, 0, 0, 0, 0x90};
        encode_u32(jump + 1, (u32)hook_highfps_csd_textured - PSU_B_CSD_SUBMIT_TEXTURED - 5);
        if (!stage_patch(PSU_B_CSD_SUBMIT_TEXTURED, jump, 6))
            return -1;
    }
    {
        u8 jump[6] = {0xe9, 0, 0, 0, 0, 0x90};
        encode_u32(jump + 1, (u32)hook_highfps_csd_plain - PSU_B_CSD_SUBMIT_PLAIN - 5);
        if (!stage_patch(PSU_B_CSD_SUBMIT_PLAIN, jump, 6))
            return -1;
    }
    {
        u8 jump[6] = {0xe9, 0, 0, 0, 0, 0x90};
        encode_u32(jump + 1, (u32)hook_highfps_csd_multi - PSU_B_CSD_SUBMIT_MULTI - 5);
        if (!stage_patch(PSU_B_CSD_SUBMIT_MULTI, jump, 6))
            return -1;
    }
    {
        u8 jump[6] = {0xe9, 0, 0, 0, 0, 0x90};
        encode_u32(jump + 1, (u32)hook_highfps_csd_compact - PSU_B_CSD_SUBMIT_COMPACT - 5);
        if (!stage_patch(PSU_B_CSD_SUBMIT_COMPACT, jump, 6))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_WRAPPER_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_WRAPPER, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_RETURN_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_RETURN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_INNER_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_INNER, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_RATIO_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_RATIO, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_OUTPUT_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_OUTPUT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_TINT_PTR_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_TINT_PTR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_AFFINE_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_AFFINE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_ORIGIN_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_ORIGIN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHED_STATUS_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHED_STATUS, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHED_RANK_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHED_RANK, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_TEXT_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_TEXT, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_ICON_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_ICON, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_MIXED_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_MIXED, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_596_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_596, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_5AE_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_5AE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_5AEB_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_5AEB, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_5B6_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_5B6, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_5BB1_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_5BB1, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_5BBC_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_5BBC, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_5BE_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_5BE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_B_CSD_ANCHOR_CACHE_69C_SIG;
        if (!b_match_dependency(PSU_B_CSD_ANCHOR_CACHE_69C, sig, COUNT(sig)))
            return -1;
    }
    if (!b_stage_call(PSU_B_CSD_ANCHOR_SITE, PSU_B_CSD_ANCHOR_INNER, (u32)hook_highfps_csd_anchor))
        return -1;
    if (!b_stage_call(PSU_B_CSD_CAST_SITE, PSU_B_CSD_CAST, (u32)hook_highfps_csd_cast))
        return -1;
    if (!b_stage_call(PSU_B_CSD_EVAL_SITE, PSU_B_CSD_EVAL, (u32)hook_highfps_csd_eval) ||
        !b_stage_call(PSU_B_CSD_DRAW_SITE, PSU_B_CSD_DRAW, (u32)hook_highfps_csd_draw) ||
        !b_stage_call(PSU_B_CSD_CHANNEL_SITE, PSU_B_CSD_CHANNEL, (u32)hook_highfps_csd_channel))
        return -1;
    if (!b_stage_call(PSU_B_MATERIAL_EVAL_SITE, PSU_B_MATERIAL_EVAL, (u32)hook_highfps_material_eval))
        return -1;
    return b_stage_call(PSU_B_FRAME_SITE, PSU_B_FRAME, (u32)hook_highfps_frame) &&
                   b_stage_call(PSU_B_CAMERA_SITE, PSU_B_CAMERA, (u32)hook_highfps_camera) &&
                   b_stage_call(PSU_B_DRAW_A_SITE, PSU_B_DRAW_A, (u32)hook_highfps_draw_a) &&
                   b_stage_call(PSU_B_DRAW_B_SITE, PSU_B_DRAW_B, (u32)hook_highfps_draw_b) &&
                   b_stage_jump(PSU_B_FONT_SITE, font, (u32)hook_highfps_font) &&
                   b_stage_jump(PSU_B_GROUP_SITE, group, (u32)hook_highfps_group) &&
                   b_stage_jump(PSU_B_LOCK_SITE, lock, (u32)hook_highfps_lock) &&
                   b_stage_call(PSU_B_PACE_SITE, PSU_B_PACE, (u32)hook_highfps_pace_scope) &&
                   b_stage_call(PSU_B_LOD_PALETTE_A_SITE, PSU_B_LOD_PALETTE, (u32)hook_highfps_lod_pose) &&
                   b_stage_call(PSU_B_LOD_PALETTE_B_SITE, PSU_B_LOD_PALETTE, (u32)hook_highfps_lod_pose)
               ? 1
               : -1;
}
