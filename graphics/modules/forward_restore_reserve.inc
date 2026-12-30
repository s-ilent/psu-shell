/* Reserve independent caller-state blocks before any colour can be withheld.
 * Capture only at the actual boundary; admission-time contents are stale.
 * Both resources belong to a single suffix and are released on drain/reset. */
static void *fw_restore_blocks[2];
static u32 fw_reserve_failures, fw_capture_retries, fw_capture_failures, fw_restore_retries;
static u32 fw_captured_mask;
static void fw_restore_drop(void)
{
    for(u32 i=0;i<2;i++)ms_release(&fw_restore_blocks[i]);
    fw_captured_mask=0;
}
static int fw_restore_reserve(void* d)
{
    if(fw_restore_blocks[0]&&fw_restore_blocks[1])return 1;
    fw_restore_drop();
    for(u32 i=0;i<2;i++){
        if(GM(d,59,GBStateBlock)(d,1,&fw_restore_blocks[i])<0||!fw_restore_blocks[i]){
            fw_reserve_failures++;fw_restore_drop();return 0;
        }
    }
    return 1;
}
static int fw_restore_capture(void* d)
{
    fw_captured_mask=0;
    for(u32 i=0;i<2;i++){
        void* b=fw_restore_blocks[i];
        if(b&&GM(b,4,G0)(b)>=0)fw_captured_mask|=1u<<i;
        else if(i==0)fw_capture_retries++;
    }
    if(fw_captured_mask)return 1;
    /* Both existing objects rejected Capture. No device mutation has taken
       place yet; a newly captured block is a valid last-chance snapshot. */
    ms_release(&fw_restore_blocks[0]);
    if(GM(d,59,GBStateBlock)(d,1,&fw_restore_blocks[0])>=0&&fw_restore_blocks[0]){
        fw_captured_mask=1;return 1;
    }
    fw_capture_failures++;return 0;
}
static int fw_restore_apply(void)
{
    for(u32 i=0;i<2;i++)if(fw_captured_mask&(1u<<i)){
        if(ms_restore_block(fw_restore_blocks[i])>=0)return 1;
        fw_restore_retries++;
    }
    return 0;
}
