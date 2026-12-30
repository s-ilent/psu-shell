/* Six native lighting rows packed for PS c80..85. Keep the one contiguous VS read. */
#ifndef PSU_NATIVE_PIXEL_CONSTANTS_INC
#define PSU_NATIVE_PIXEL_CONSTANTS_INC
static int ns_pixel_read(void* d,float* packed)
{
    static const u32 row[6]={0,2,4,7,9,11};
    float bank[48];
    if(GM(d,95,GBConst)(d,39,bank,12)<0)return 0;
    for(u32 i=0;i<6;i++)
        for(u32 j=0;j<4;j++)packed[i*4+j]=bank[row[i]*4+j];
    return 1;
}
#endif
