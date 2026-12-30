/* Appended to the actual prepare_list_icon translation unit by the runner. */
static unsigned checks;
static void ck(int x){HOST_CHECK(x);++checks;}
static u32 bits(float f){u32 u;memcpy(&u,&f,4);return u;}
static float flt(u32 u){float f;memcpy(&f,&u,4);return f;}
static void near(float a,float b){ck(fabsf(a-b)<.02f);}
int main(void)
{
    static const u32 sizes[][2]={{1366,768},{1920,1080},{3840,2160},{1280,800},{1920,1200},
        {2560,1080},{3440,1440},{5120,1440},{7680,720},{1280,1280},{3840,2161}};
    static const float xx[]={-9,-7,0,8,16,96,320,639,641}, yy[]={-9,-7,0,8,16,54,240,479,481};
    static const u32 ids[]={999,1000,1124,1999,2000};
    for(unsigned d=0;d<sizeof sizes/sizeof sizes[0];++d){
        width=sizes[d][0];height=sizes[d][1];
        float rx=(width-1280.f)*.075f,ry=(height-720.f)*.075f;
        for(u32 p=50;p<=100;p++){
            ui_scale_percent=p;
            for(unsigned x=0;x<sizeof xx/sizeof xx[0];++x)for(unsigned y=0;y<sizeof yy/sizeof yy[0];++y)
            for(unsigned i=0;i<sizeof ids/sizeof ids[0];++i){
                u32 r[12]={ids[i],0xffaabbcc,bits(rx+xx[x]),bits(ry+yy[y]),bits(-1),bits(1),bits(rx+3),bits(ry+4),bits(128),bits(48),0xc1200000,0x12345678},before[12];
                memcpy(before,r,sizeof r);
                int expected=ids[i]>=1000&&ids[i]<2000&&xx[x]>=-8&&xx[x]<=640&&yy[y]>=-8&&yy[y]<=480;
                const u32 *out=prepare_list_icon(r,1,PSU_VA_57E099);
                ck(!memcmp(r,before,sizeof r));ck((out!=r)==expected);
                if(!expected)continue;
                ck(out[0]==r[0]&&out[1]==r[1]&&out[10]==r[10]&&out[11]==r[11]);
                float sx=width/1280.f,sy=height/720.f,k=p/100.f;
                int fit=psu_uniform_fit_display(width,height);
                if(fit)sx=sy=fminf(sx,sy);
                for(unsigned j=2;j<=9;j++){
                    float scale=(j%2?sy:sx),pivot=(j%2?height:width)*.075f,rebase=j%2?ry:rx,v=flt(r[j]);
                    float want=j==2||j==3||j==6||j==7?(fit?pivot+(v-pivot)*scale*k:pivot+((v-rebase)*scale-pivot)*k):v*scale*k;
                    near(flt(out[j]),want);
                }
            }
        }
    }
    width=3440;height=1440;ui_scale_percent=75;
    u32 r[12]={1000,0xffffffff,bits((3440-1280)*.075f+16),bits((1440-720)*.075f+8),bits(1),bits(1),0,0,bits(9999),bits(9999),0,0};
    ck(prepare_list_icon(r,1,PSU_VA_57E099)!=r);
    ck(prepare_list_icon(r,0,PSU_VA_57E099)==r);ck(prepare_list_icon(r,1,0)==r);ck(!prepare_list_icon(0,1,PSU_VA_57E099));
    anchor_offset_known=0;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);anchor_offset_known=1;
    anchor_offset_active=0;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);anchor_offset_active=1;
    r[2]=0x7fc00000;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);r[2]=bits(180);
    r[4]=0x7f800000;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);r[4]=bits(1);
    width=1280;height=720;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);
    width=1280;height=960;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);
    width=720;height=1280;ck(prepare_list_icon(r,1,PSU_VA_57E099)==r);
    printf("%u actual row enqueue classification, clip, mapping and rejection checks PASS\n",checks);
}
