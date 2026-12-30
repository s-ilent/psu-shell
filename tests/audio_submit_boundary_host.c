/* Actual integrated submission paths, with native calls mocked. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main earlier_profile_fixture
#include "audio_persistence_host.c"
#undef main
#pragma GCC diagnostic pop
int main(void){
    map(0xa6a000,4096);owner=map(0x20000000,4096);state=map(0x21000000,0x10000);
    char *unreadable=map(0x22000000,4096);HOST_CHECK(!mprotect(unreadable,4096,PROT_NONE));
    word((void*)PSU_SPATIAL_OWNER,0,(uint32_t)(uintptr_t)owner);word(owner,0,PSU_SPATIAL_VTABLE);
    psu_spatial_vec *origin=(psu_spatial_vec*)(owner+PSU_SPATIAL_ORIGIN),*look=(psu_spatial_vec*)(owner+PSU_PERSIST_LOOK);
    *look=(psu_spatial_vec){0,0,-1};
    char *caller=owner+0x900,*frame=owner+0xa00,*r=owner+PSU_PERSIST_RECORDS,*b=spatial_bank(state,0);
    psu_spatial_vec *source=(psu_spatial_vec*)(r+0x18);*source=(psu_spatial_vec){0,100,0};
    uint32_t *id=(uint32_t*)(b+PSU_PERSIST_GENERATION),desc[16]={64},original[16]={64};
    psu_spatial_vec *pos=(psu_spatial_vec*)(desc+1);*pos=(psu_spatial_vec){0,0,3.15f};memcpy(original,desc,64);
    b[0]=4;b[1]=1;*id=7;word(b,PSU_PERSIST_3D,1);state[PSU_PERSIST_POSITION_ENABLED]=1;
    /* No game-side memory access before ownership, even if frame is unreadable. */
    HOST_CHECK(psu_spatial_submit(unreadable,id,desc,0)==0&&!memcmp(desc,original,64));
    HOST_CHECK(spatial_online_submit_owned((void*)unreadable,id,desc,0,0x12345678)==0&&!memcmp(desc,original,64));
    HOST_CHECK(hook_spatial_start()==0);tid=2;
    HOST_CHECK(psu_spatial_submit(unreadable,id,desc,0)==0&&!memcmp(desc,original,64));
    HOST_CHECK(spatial_online_submit_owned((void*)unreadable,id,desc,0,0x12345678)==0&&!memcmp(desc,original,64));
    HOST_CHECK(!enters&&!persistent_count&&submits==4);tid=1;
    word(frame,0,(uint32_t)(uintptr_t)caller);word(frame,4,0x76f6ab);word(frame,12,(uint32_t)(uintptr_t)(caller-0xc));
    word(caller,0xc,(uint32_t)(uintptr_t)source);word(caller,-0x28,(uint32_t)(uintptr_t)owner);word(caller,-8,(uint32_t)(uintptr_t)(r+4));word(caller,0x18,0x3f800000);
    HOST_CHECK(psu_spatial_submit(frame,id,desc,0)==0&&!memcmp(desc,original,64)&&!persistent_count);
    word(caller,-8,(uint32_t)(uintptr_t)r);word(caller,0x18,0xbf800000);
    HOST_CHECK(psu_spatial_submit(frame,id,desc,0)==0&&!memcmp(desc,original,64)&&!persistent_count);
    word(caller,0x18,0x3f800000);
    HOST_CHECK(psu_spatial_submit(frame,id,desc,0)==0&&persistent_count==1&&fabs(pos->y-3.1875)<.001);
    HOST_CHECK(hook_spatial_stop()==0);mock_vtable=PSU_ONLINE_SPATIAL_VTABLE;word(owner,0,mock_vtable);
    HOST_CHECK(hook_spatial_start()==0);uint32_t *of=(uint32_t*)frame,*scope=(uint32_t*)caller;
    memset(scope,0,96);memset(of,0,16);
    of[0]=(uint32_t)(uintptr_t)scope;of[1]=0x12345678;of[2]=0x1234;of[3]=0x5678;
    scope[1]=(uint32_t)(uintptr_t)(r+4);scope[2]=(uint32_t)(uintptr_t)owner;scope[3]=(uint32_t)(uintptr_t)source;scope[4]=0x3f800000;scope[5]=0x753874;scope[6]=of[2];scope[7]=of[3];scope[18]=456;
    memcpy(desc,original,64);
    HOST_CHECK(spatial_online_submit_owned(of,id,desc,0,0x12345678)==0&&!memcmp(desc,original,64)&&!persistent_count);
    scope[1]=(uint32_t)(uintptr_t)r;scope[4]=0x7fc00000;
    HOST_CHECK(spatial_online_submit_owned(of,id,desc,0,0x12345678)==0&&!memcmp(desc,original,64)&&!persistent_count);
    scope[4]=0x3f800000;
    HOST_CHECK(spatial_online_submit_owned(of,id,desc,0,0x12345678)==0&&persistent_count==1&&fabs(pos->y-3.1875)<.001);
    word(r,0,2);word(r,4,456);word(r,8,(uint32_t)(uintptr_t)id);origin->y=50;look->y=50;
    hook_spatial_tick();HOST_CHECK(moves==1&&fabs(last.y-1.59375)<.001);
    hook_spatial_stop();HOST_CHECK(submits==10&&!depth&&!persistent_count);
    puts("10 boundary forwards, inaccessible pre-start/worker frames, malformed unchanged, valid projection and persistence PASS");
    return 0;
}
