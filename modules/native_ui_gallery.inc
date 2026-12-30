/* Native UI gallery: isolated generation-bearing Sirent selector.
 * Commands execute after the native pacer, not within EndScene. */
static u32 gallery_action, gallery_generation, gallery_status, gallery_fixture;
/* Original TDialogSolo callback subobject. Callbacks access only the
 * handle at +8/+c and the result/closed fields at +10/+4. */
static u32 gallery_dialog[0x54 / 4];
static void gallery_log(const char* message)
{
    char line[160], *p = line;
    const char* end = line + sizeof(line) - 3;
    p = put(p, end, "native UI gallery: ");
    p = put(p, end, message);
    emit("ui", line, p, sizeof(line));
}
static u32* gallery_lookup(void)
{
    if ((gallery_dialog[2]&gallery_dialog[3])==0xffffffffu || !*(volatile u32*)0xd5df78u) return 0;
    return ((u32*(__cdecl*)(u32,u32))0x5551a0u)(gallery_dialog[2],gallery_dialog[3]);
}
static int gallery_owned(const u32* obj)
{
    u32 vt=gallery_fixture==PSU_GALLERY_MESSAGE?0x8b78d4u:
        gallery_fixture==PSU_GALLERY_REWARD?0x8b7a64u:0x8b85f4u;
    return obj && obj[0]==vt && obj[0xc4/4]==(u32)gallery_dialog && obj[0x88/4]==vt-12;
}
static void gallery_forget(void)
{
    gallery_dialog[2]=gallery_dialog[3]=0xffffffffu;
    gallery_fixture=0;
}
static void gallery_create_selector(void)
{
    /* TDialogSolo::create: native ESI = dialog subobject. It creates the
       selector, appends native row descriptors, positions it and selects row 0. */
    u32* dialog=gallery_dialog;
    __asm { mov esi,dialog }
    __asm { mov eax,0x5fa6f0 }
    __asm { call eax }
}
static void gallery_close(u32* obj)
{
    u32 target=obj[0]==0x8b85f4u?0x57dbb0u:0x573bb0u;
    ((void(__thiscall*)(void*))target)(obj);
}
static unsigned long long gallery_reward_factory(const unsigned short* text,u32 parent)
{
    /* Message2 takes text in EBX, the native four-word caller-cleaned
       argument sequence is parent, callback, attributes, page indicator. */
    u32 lo,hi,callback=(u32)gallery_dialog;
    __asm {
        mov ebx,text
        push 1
        push 30h
        push callback
        push parent
        mov eax,57c2a0h
        call eax
        add esp,16
        mov lo,eax
        mov hi,edx
    }
    return ((unsigned long long)hi<<32)|lo;
}
static int gallery_spawn(u32 fixture)
{
    static const unsigned short* const labels[][3]={
        {L"Hunter",L"Ranger",L"Force"},
        {L"Short",L"A significantly longer choice",L"0123456789 ABCDEFG"},
        {L"Confirm",L"Cancel",L"Return to field"}
    };
    u32 *obj;
    unsigned long long handle;
    float position[2];
    u32 w=*(volatile u32*)PSU_SCREEN_WIDTH,h=*(volatile u32*)PSU_SCREEN_HEIGHT;
    static const unsigned short message[]=L"Native UI gallery.\nThe game renders this message.\n0123456789 ABCDEFG";
    static const unsigned short reward[]=L"33 mission points received.";
    if (fixture<1 || fixture>PSU_GALLERY_REWARD || !w || !h) return 0;
    for (u32 i=0;i<COUNT(gallery_dialog);i++) gallery_dialog[i]=0;
    gallery_dialog[0]=0x8c5eccu;
    gallery_dialog[1]=0x100u; /* cancel allowed */
    gallery_dialog[2]=gallery_dialog[3]=gallery_dialog[4]=0xffffffffu;
    /* Native message caller 6a4a47 attaches to the dialogue task root.
       A null parent only allocates an unlinked task (553df0). */
    u32 parent=*(volatile u32*)0xd5df58u;
    if (!parent) return 0;
    if (fixture==PSU_GALLERY_MESSAGE)
        handle=((unsigned long long(__cdecl*)(u32,const unsigned short*,u32*,u32))0x57b940u)(parent,message,gallery_dialog,0x38);
    else if (fixture==PSU_GALLERY_REWARD)
        handle=gallery_reward_factory(reward,parent);
    else
    {
        gallery_dialog[0x14/4]=3;
        for (u32 i=0;i<3;i++) gallery_dialog[0x18/4+i]=(u32)labels[fixture-1][i];
        gallery_dialog[0x40/4]=(u32)gallery_dialog;
        gallery_dialog[0x44/4]=floatbits(w*(fixture==2?0.44f:0.32f));
        gallery_dialog[0x48/4]=floatbits(h*(fixture==3?0.58f:0.28f));
        gallery_dialog[0x4c/4]=parent;
        gallery_dialog[0x50/4]=0;
        gallery_create_selector();
        handle=((unsigned long long)gallery_dialog[3]<<32)|gallery_dialog[2];
    }
    gallery_fixture=fixture;
    gallery_dialog[2]=(u32)handle; gallery_dialog[3]=(u32)(handle>>32);
    obj=gallery_lookup();
    if (!obj) {gallery_forget();return 0;}
    if (!gallery_owned(obj) || !(obj[7]&0x400000u)) {gallery_fixture=fixture;return 0;}
    obj[0xac/4]=0; /* native TDialogSolo placement mode */
    if (fixture>=PSU_GALLERY_MESSAGE)
    {
        float size[2];
        position[0]=w*.32f;position[1]=h*(fixture==PSU_GALLERY_REWARD?.70f:.28f);
        size[0]=fixture==PSU_GALLERY_REWARD?w*.56f:300.0f;
        size[1]=fixture==PSU_GALLERY_REWARD?30.0f:90.0f;
        ((void(__thiscall*)(void*,float*))0x572b20u)(obj,position);
        ((void(__thiscall*)(void*,float*))0x572c70u)(obj,size);
        if (fixture==PSU_GALLERY_MESSAGE) ((void(__thiscall*)(void*))0x573250u)(obj);
        return 1;
    }
    gallery_fixture=fixture;
    return 1;
}
static void gallery_after_pace(void)
{
    static int initialized;
    u32 action=gallery_action, *obj=0;
    if (b_active || render_scene_open) return;
    if (active_executable != PSU_EXEC_AOTI_OFFLINE) return;
    if (!initialized) {initialized=1;gallery_forget();gallery_log("direct gallery initialized");}
    if (gallery_fixture)
    {
        obj=gallery_lookup();
        if (!obj) {gallery_forget();gallery_log("native handle released");}
        else if (!gallery_owned(obj)) {gallery_status=4;gallery_action=0;return;}
    }
    if (!obj) gallery_status=1;
    else if ((gallery_dialog[1]&255u) || !(obj[7]&0x400000u)) gallery_status=3;
    else if (gallery_status!=3) gallery_status=2;
    if (!action) return;
    gallery_action=0;
    if (action==PSU_GALLERY_CLOSE && obj && gallery_status==2)
    {
        gallery_close(obj);gallery_status=3;gallery_log("native close requested");
    }
    else if (action>=PSU_GALLERY_TYPES && action<=PSU_GALLERY_REWARD && !obj)
    {
        if (!*(volatile u32*)0xd535d8u || !*(volatile u32*)0xd5df78u)
        {gallery_status=4;gallery_log("native task allocator not initialized");return;}
        gallery_log("calling native fixture factory");
        if (gallery_spawn(action)) {gallery_status=2;gallery_log("native fixture created");}
        else {gallery_status=4;gallery_log("native fixture creation failed");}
    }
    b_armed=0;b_warm=0;b_font.valid=0;
}
