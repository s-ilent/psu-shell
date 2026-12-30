/* Run separately with the real generated source tables and a mock D3D9 device. */
#define PSU_NATIVE_SHARED_CANDIDATE 1
#define main reference_transaction_main
#include "native_shader_transaction_test.c"
#undef main

int main(void)
{
    NSChange c;
    vt[1] = add;
    vt[3] = blob_ptr;
    vt[4] = getcode;
    blob.vt = vt;
    dev.vt = dv;
    dv[58] = getstate;
    dv[93] = getvs;
    dv[108] = getps;
    dv[91] = dv[106] = create;
    dv[92] = setvs;
    dv[107] = setps;
    dv[57] = setstate;
    dv[109] = setconst;
    dv[110] = getconst;
    dv[95] = getlight;
    for (unsigned slot = 0; slot < NS_SLOTS; ++slot)
    {
        /* Shared success, draw rejection, reference success and rejection.
         * Both failures must preserve independently verified AO identity. */
        setup(slot, gd_names[slot]);
        u32 before = ns_shared_draws;
        HOST_CHECK(ns_begin(&dev, &c) && c.shared && c.slot == slot);
        HOST_CHECK(!ns_finish(&dev, &c, 0) && ns_shared_draws == before + 1);
        restored();
        HOST_CHECK(ns_begin(&dev, &c) && c.shared);
        HOST_CHECK(ns_finish(&dev, &c, -1));
        restored();
        HOST_CHECK(ns_shared_slot_faults == (1u << slot) && !ns_slot_faults);
        HOST_CHECK(ns_live_pair(slot, bound[0], bound[1]));
        HOST_CHECK(ns_begin(&dev, &c) && !c.shared && compile_calls == 4);
        HOST_CHECK(!ns_finish(&dev, &c, 0));
        restored();
        HOST_CHECK(ns_begin(&dev, &c) && !c.shared);
        HOST_CHECK(ns_finish(&dev, &c, -1));
        restored();
        HOST_CHECK(ns_slot_faults == (1u << slot) && !ns_fault);
        HOST_CHECK(!ns_begin(&dev, &c) && c.slot == slot);
        HOST_CHECK(ns_live_pair(c.slot, bound[0], bound[1]) && compile_calls == 4);
        restored();
        /* Replacing original identities invalidates both implementation faults. */
        for (unsigned j = 0; j < 2; ++j)
        {
            alternate[j] = original[j];
            alternate[j].refs = 1;
            live_objects[j][slot] = bound[j] = &alternate[j];
            --original[j].refs;
        }
        HOST_CHECK(ns_begin(&dev, &c) && c.shared && !ns_shared_slot_faults && !ns_slot_faults);
        HOST_CHECK(!ns_finish(&dev, &c, 0));
        HOST_CHECK(ns_live_pair(slot, bound[0], bound[1]));
        ns_free();
        HOST_CHECK(alternate[0].refs == 1 && alternate[1].refs == 1);
        HOST_CHECK(!replacement[0].refs && !replacement[1].refs && !allocs && !blob.refs);
    }
    for (unsigned write = 1; write <= 2; ++write)
    {
        setup(4, gd_names[4]);
        fail_write = write;
        HOST_CHECK(!ns_begin(&dev, &c) && !ns_fault);
        restored();
        HOST_CHECK(ns_shared_slot_faults == (1u << 4) && !ns_slot_faults);
        HOST_CHECK(ns_begin(&dev, &c) && !c.shared);
        HOST_CHECK(!ns_finish(&dev, &c, 0));
        restored();
    }
    setup(4, gd_names[4]);
    HOST_CHECK(ns_begin(&dev, &c) && c.shared);
    fail_all = 1;
    HOST_CHECK(ns_finish(&dev, &c, -1) == -1 && ns_fault && pl_fault);
    ns_free();
    HOST_CHECK(!replacement[0].refs && !replacement[1].refs && !allocs && !blob.refs);
    for (unsigned slot = 0; slot < NS_SLOTS; ++slot)
    {
        setup(slot, gd_names[slot]);
        fog = 1;
        mock_fog_ok = 1;
        mock_fog_values[3] = 3;
        float old[12];
        memcpy(old, mock_pixel_constants, sizeof old);
        if (slot < 2 || slot > 13)
        {
            HOST_CHECK(ns_begin(&dev, &c) == 0 && !writes && fog == 1);
            restored();
            continue;
        }
        HOST_CHECK(ns_begin(&dev, &c) == 1 && c.fog && c.shared && fog == 0);
        HOST_CHECK(!memcmp(mock_pixel_constants, mock_fog_values, sizeof old));
        HOST_CHECK(ns_finish(&dev, &c, 0) == 0);
        restored();
        HOST_CHECK(fog == 1 && !memcmp(mock_pixel_constants, old, sizeof old));
        HOST_CHECK(ns_begin(&dev, &c) == 1 && ns_finish(&dev, &c, -1) == 1);
        restored();
        HOST_CHECK(ns_fog_slot_faults == (1u << slot) && !ns_shared_slot_faults && !ns_slot_faults);
        HOST_CHECK(fog == 1 && !memcmp(mock_pixel_constants, old, sizeof old));
        HOST_CHECK(ns_begin(&dev, &c) == 0 && ns_live_pair(slot, bound[0], bound[1]));
        fog = 0;
        HOST_CHECK(ns_begin(&dev, &c) == 1 && !c.fog && c.shared && ns_finish(&dev, &c, 0) == 0);
        restored();
    }
    for (unsigned fail = 1; fail <= 4; ++fail)
    {
        setup(4, gd_names[4]);
        fog = mock_fog_ok = 1;
        mock_fog_values[3] = 2;
        float old[12];
        memcpy(old, mock_pixel_constants, sizeof old);
        fail_write = fail;
        HOST_CHECK(ns_begin(&dev, &c) == 0 && !ns_fault && ns_fog_slot_faults == (1u << 4));
        restored();
        HOST_CHECK(fog == 1 && !memcmp(mock_pixel_constants, old, sizeof old));
    }
    setup(4, gd_names[4]);
    fog = mock_fog_ok = fail_all = 1;
    mock_fog_values[3] = 1;
    HOST_CHECK(ns_begin(&dev, &c) == -1 && ns_fault && pl_fault);
    ns_free();
    for (unsigned i = 0; i < NS_ARCHIVE_FAMILIES; ++i)
    {
        setup(0, ns_archive_names[i]);
        memset(live_objects, 0, sizeof live_objects);
        u32 before = ns_archive_draws;
        HOST_CHECK(ns_begin(&dev, &c) == 1 && c.shared && c.slot == NS_SLOTS + i);
        HOST_CHECK(!ns_finish(&dev, &c, 0) && ns_archive_draws == before + 1);
        restored();
        HOST_CHECK(ns_begin(&dev, &c) == 1 && !ns_finish(&dev, &c, 0) && code_reads == 4);
        restored();
        HOST_CHECK(!ns_live_pair(NS_SLOTS + i, bound[0], bound[1])); /* no native AO identity */
        fog = mock_fog_ok = 1;
        mock_fog_values[3] = 3;
        HOST_CHECK(!ns_begin(&dev, &c));
        restored();
        fog = 0;
        HOST_CHECK(ns_begin(&dev, &c) == 1 && ns_finish(&dev, &c, -1) == 1);
        restored();
        HOST_CHECK(ns_begin(&dev, &c) == 1 && !c.shared && !ns_finish(&dev, &c, 0));
        restored();
        ns_free();
        HOST_CHECK(original[0].refs == 1 && original[1].refs == 1);
    }
    /* Exact ordinary scene bytecode without named ownership is not white-pass ownership. */
    setup(4, gd_names[4]);
    memset(live_objects, 0, sizeof live_objects);
    HOST_CHECK(!ns_begin(&dev, &c) && code_reads == 4 && !writes);
    restored();
    HOST_CHECK(!ns_begin(&dev, &c) && code_reads == 4 && !writes);
    restored();
    mock_owner = 0;
    HOST_CHECK(!ns_begin(&dev, &c) && original[0].refs == 1 && original[1].refs == 1);
    ns_free();
    /* Every attempted mutation has exactly one restoration. Failed early
     * binds must not touch later shader/constant/state fields. */
    for (unsigned mode = 0; mode < 2; ++mode)
    {
        unsigned count = mode ? 4 : 2;
        for (unsigned fail = 1; fail <= count; ++fail)
        {
            setup(4, gd_names[4]);
            fog = mock_fog_ok = mode;
            mock_fog_values[3] = 3;
            float old[12];
            memcpy(old, mock_pixel_constants, sizeof old);
            fail_write = fail;
            HOST_CHECK(ns_begin(&dev, &c) == 0 && !ns_fault && writes == 2 * fail);
            restored();
            HOST_CHECK(fog == mode && !memcmp(old, mock_pixel_constants, sizeof old));
        }
        for (unsigned fail = 1; fail <= count; ++fail)
        {
            for (unsigned rejected = 0; rejected < 2; ++rejected)
            {
                setup(4, gd_names[4]);
                fog = mock_fog_ok = mode;
                mock_fog_values[3] = 3;
                HOST_CHECK(ns_begin(&dev, &c) == 1 && writes == count);
                fail_write = count + fail;
                HOST_CHECK(ns_finish(&dev, &c, rejected ? -1 : 0) == -1);
                HOST_CHECK(ns_fault && pl_fault && writes == 2 * count);
                HOST_CHECK(!c.active && !c.writes && !c.vs && !c.ps && !allocs && !blob.refs);
                ns_free();
                HOST_CHECK(original[0].refs == 1 && original[1].refs == 1);
                HOST_CHECK(!replacement[0].refs && !replacement[1].refs);
            }
        }
    }
    /* Reading fog constants fails before any mutation. */
    setup(4, gd_names[4]);
    fog = mock_fog_ok = 1;
    mock_fog_values[3] = 3;
    fail_read = 4;
    HOST_CHECK(ns_begin(&dev, &c) == 0 && !writes && !ns_fault);
    restored();
    ns_free();
    for (unsigned slot = 9; slot <= 10; slot++)
        for (unsigned mode = 0; mode < 2; mode++)
        {
            setup(slot, gd_names[slot]);
            mock_pixel_ok = 1;
            fog = mock_fog_ok = mode;
            mock_fog_values[3] = 3;
            float old[24];
            memcpy(old, mock_pixel_light, sizeof old);
            HOST_CHECK(ns_begin(&dev, &c) == 1 && c.pixel_lit && c.shared);
            static const unsigned rows[]={0,2,4,7,9,11};
            for(unsigned i=0;i<6;i++) HOST_CHECK(!memcmp(mock_vertex_light+rows[i]*4,mock_pixel_light+i*4,4*sizeof(float)));
            HOST_CHECK(ns_finish(&dev, &c, 0) == 0);
            restored();
            HOST_CHECK(!memcmp(old, mock_pixel_light, sizeof old) && fog == mode);
            HOST_CHECK(ns_begin(&dev, &c) == 1 && c.pixel_lit);
            HOST_CHECK(ns_finish(&dev, &c, -1) == 1);
            restored();
            HOST_CHECK(ns_pixel_faults[mode] == (1u << slot));
            HOST_CHECK(ns_begin(&dev, &c) == 1 && !c.pixel_lit && c.shared);
            HOST_CHECK(!ns_finish(&dev, &c, 0));
            restored();
        }
    ns_free();
    puts("PASS shared/reference/fog, per-pixel lighting and archive-only transactions");
    return 0;
}
