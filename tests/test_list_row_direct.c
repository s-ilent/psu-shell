/* Compiled with the actual row adapter and selectable owner policies. */
static unsigned checks;
static void ck(int ok){HOST_CHECK(ok);++checks;}
static u32 bits(float f){u32 u;memcpy(&u,&f,4);return u;}
static float flt(u32 u){float f;memcpy(&f,&u,4);return f;}
static void near(float a,float b){ck(fabsf(a-b)<.02f);}
static u32 *setup(unsigned site,unsigned kind)
{
    unsigned extra=site==2?0:3;
    float rx=(width-1280.f)*.075f,ry=(height-720.f)*.075f;
    memset(obj,0,sizeof obj);memset(stack,0,sizeof stack);
    ck((uintptr_t)obj<=UINT32_MAX);
    obj[0]=kind==24?PSU_LOBBY_ACTION_VTABLE:kind==28?PSU_VA_8B85F4:PSU_VA_8B769C;
    obj[0x90/4]=1;obj[0xac/4]=kind==28?0:1;
    obj[0x88/4]=kind==24?PSU_LOBBY_ACTION_WRAPPER:kind==28?PSU_SCRIPT_SELECT_CSD_VTABLE:0;
    obj[0xa4/4]=kind==28?0x18:0;
    float x=kind==24?width-rx-300:kind==28?width*.6f:rx+16;
    float y=kind==24?height-ry-180:kind==28?height*.45f:ry+16;
    obj[0x38/4]=bits(x);obj[0x3c/4]=bits(y);obj[0x40/4]=bits(160);obj[0x44/4]=bits(64);
    project=(Project){(u32)(uintptr_t)obj,obj[0],PSU_VA_5736B6,0,kind==24?2:1};
    stack[0]=raw_sites[site]+5;stack[22+extra]=PSU_VA_57E099;stack[6+extra]=(u32)(uintptr_t)obj;
    u32* v=stack+10+extra;
    for(unsigned i=0;i<4;i++){v[i*3]=bits(x+((i&1)?24:0));v[i*3+1]=bits(y+(i/2?12:0));v[i*3+2]=0xffa1b2c3+i;}
    return v;
}
int main(void)
{
    static const u32 dims[][2]={{1366,768},{1920,1080},{3840,2160},{1280,800},{1920,1200},{2560,1080},{3440,1440},{5120,1440},{7680,720},{1280,1280},{3840,2161}};
    static const unsigned kinds[]={25,24,28};
    OwnerTransform saved={31,123,456,7,8};
    for(unsigned r=0;r<COUNT(dims);++r){width=dims[r][0];height=dims[r][1];
        for(unsigned site=0;site<3;site++)for(unsigned k=0;k<3;k++)for(unsigned pct=50;pct<=100;pct++){
            ui_scale_percent=pct;u32 *v=setup(site,kinds[k]),before[40],original_obj[COUNT(obj)];
            memcpy(before,stack,sizeof before);memcpy(original_obj,obj,sizeof obj);
            begin_selectable_text(obj,width,height);OwnerTransform t=owner_scope;ck(t.kind==kinds[k]);
            owner_scope=saved;unsigned n=draw_count;hook_row_direct(1,v,4,.375f);
            ck(draw_count==n+1&&forwarded==1&&draw_depth==.375f&&draw_source!=v);
            ck(!memcmp(&owner_scope,&saved,sizeof saved)&&!memcmp(stack,before,sizeof before)&&!memcmp(obj,original_obj,sizeof obj));
            for(unsigned i=0;i<4;i++){
                float x,y;ck(owner_map_point(&t,width,height,flt(v[i*3]),flt(v[i*3+1]),&x,&y));
                near(flt(out[i*3]),x);near(flt(out[i*3+1]),y);ck(out[i*3+2]==v[i*3+2]);
            }
            near(flt(out[3])-flt(out[0]),24*ui_display_axis_scale(width,height,1280));
            near(flt(out[7])-flt(out[1]),12*ui_display_axis_scale(width,height,720));
        }
    }
    width=3440;height=1440;ui_scale_percent=75;
    for(unsigned site=0;site<3;++site)for(unsigned bad=0;bad<14;++bad){
        u32 *v=setup(site,25),primitive=1,count=4,extra=site==2?0:3;
        format_value=1;anchor_offset_known=anchor_offset_active=1;
        switch(bad){case 0:stack[0]=0;break;case 1:stack[22+extra]=0;break;case 2:stack[6+extra]=0;break;
            case 3:primitive=2;break;case 4:count=3;break;case 5:format_value=2;break;case 6:obj[0]=0;break;
            case 7:project.owner=0;break;case 8:project.update_site=0;break;case 9:obj[0xa4/4]=0x20;break;
            case 10:anchor_offset_known=0;break;case 11:anchor_offset_active=0;break;case 12:v[0]=0x7fc00000;break;
            case 13:v=stack+11+extra;break;}
        owner_scope=saved;u32 n=draw_count;hook_row_direct(primitive,v,count,.375f);
        ck(draw_count==n+1&&draw_source==v&&forwarded==primitive&&draw_depth==.375f);
        ck(!memcmp(&owner_scope,&saved,sizeof saved));
    }
    anchor_offset_known=anchor_offset_active=format_value=1;
    for(unsigned site=0;site<3;site++){width=1280;height=720;u32 *v=setup(site,25);hook_row_direct(1,v,4,0);ck(draw_source==v);}
    ck(logs<=18);
    printf("%u row direct owner, exact stack, source parity, vertex/depth/colour and forwarding checks PASS\n",checks);
}
