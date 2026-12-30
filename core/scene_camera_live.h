#ifndef PSU_SCENE_CAMERA_LIVE_H
#define PSU_SCENE_CAMERA_LIVE_H
/* The native game thread owns the slot list. Preflight the whole bounded list
   before touching any dirty word; never retain a camera pointer across calls. */
typedef u32 *(*SceneLiveAccess)(u32 address,u32 bytes,int write);
static int scene_live_mark(u32 head,u32 script,u32 joint,u32 wrapper,u32 core_type,SceneLiveAccess access){
    u32 nodes[64],cores[64],*dirty[64],n=0,count=0,i;
    while(head){
        u32 *p,*c,core;
        if(n==64||!(p=access(head,16,0))||p[3]!=0)return -1;
        core=p[1];
        for(i=0;i<n;i++)if(nodes[i]==head||(core&&cores[i]==core))return -1;
        nodes[n]=head;cores[n++]=core;
        if(core&&(p[0]==joint||(head==script&&p[0]==wrapper))){
            c=access(core,0x134,1);
            if(!c||c[0]!=core_type)return -1;
            dirty[count++]=c+0x130/4;
        }
        head=p[2];
    }
    for(i=0;i<count;i++)*dirty[i]|=2u;
    return (int)count;
}
#endif
