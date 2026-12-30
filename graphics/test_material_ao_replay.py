"""Exercise isolated retained-packet replay and restoration with distinct per-draw state blocks."""
from pathlib import Path
import tempfile,subprocess
r=Path(__file__).resolve().parent
head=(r/'test_bloom_live.py').read_text().split("src=r'''",1)[1].split('static GHR draw(',1)[0]
head=head.replace('pool[100]','pool[1024]').replace('u32 type,content;','u32 type,content;u8 bytes[1024];u32 length,locked;').replace('ss[2][16]','ss[16][16]').replace('float constants[12]','float constants[312]').replace('*vb,*vs,*ps','*vb,*ib,*vs,*ps').replace('static State live,saved;','static State live,saved,blocks[1024];').replace('saved=live;return 0;','blocks[(O*)b-pool]=live;return 0;').replace('live=saved;return 0;','live=blocks[(O*)b-pool];return 0;').replace('HOST_CHECK(!i&&n==3);memcpy(live.constants,c,48);','HOST_CHECK(i+n<=78);memcpy(live.constants+i*4,c,n*16);')
head=head.replace('*out=make(bv,0,0,0);return 0;','*out=make(bv,0,0,0);blocks[(O*)*out-pool]=live;return 0;')
head=head.replace('typedef unsigned u32;', 'typedef unsigned u32;typedef unsigned char u8;')
head+=r'''
typedef GHR(*Gdrawidx)(void*,u32,int,u32,u32,u32,u32);
typedef GHR(*GSaveSurface)(const char*,u32,void*,const void*,const void*);
typedef GHR(*Gclear)(void*,u32,const void*,u32,u32,float,u32);
static void *ao_pending_texture,*dn_tex,*dn_depth;static u32 ao_pending_frame,gu_mirrored;static u32 dn_w=3840,dn_h=2160,dn_fault,pl_fault,g_material_ao_ok;
static char g_material_ao_paths[2][360];
static HANDLE GetModuleHandleA(const char*p){return 0;}static void DeleteFileA(const char*p){}
static GHR getconstant(void*d,u32 i,const float*c,u32 n){memcpy((void*)c,live.constants+4*i,16*n);return 0;}
static GHR getib(void*d,void*p){*(void**)p=live.ib;if(live.ib)add(live.ib);return 0;}
static GHR setib(void*d,void*p){live.ib=p;return 0;}
static GHR bufferdesc(void*p,void*out){O*o=p;u32 desc[6]={o->type==7?101:0,o->type,o->d.usage,0,o->length,0};memcpy(out,desc,sizeof(desc));return 0;}
static void *bufvt[14];
static GHR lockbuf(void*p,u32 off,u32 bytes,void**out,u32 flags){O*o=p;HOST_CHECK(!o->locked&&off+bytes<=o->length);HOST_CHECK(flags==0||flags==0x10);HOST_CHECK(!(flags==0x10&&(o->d.usage&8)));o->locked=1;*out=o->bytes+off;return 0;}
static GHR unlockbuf(void*p){O*o=p;HOST_CHECK(o->locked);o->locked=0;return 0;}
static GHR allocbuf(u32 type,u32 bytes,u32 usage,u32 f,u32 poolid,void**out,HANDLE*shared){HOST_CHECK(bytes<=1024&&usage==8&&!poolid&&!shared&&f==(type==6?0:101));O*o=make(bufvt,type,0,0);o->length=bytes;o->d.usage=usage;*out=o;return 0;}
static GHR allocvb(void*d,u32 b,u32 u,u32 f,u32 p,void**o,HANDLE*s){return allocbuf(6,b,u,f,p,o,s);}
static GHR allocib(void*d,u32 b,u32 u,u32 f,u32 p,void**o,HANDLE*s){return allocbuf(7,b,u,f,p,o,s);}
static GHR allocrt(void*d,u32 w,u32 h,u32 f,u32 m,u32 q,int lock,void**out,HANDLE*shared){HOST_CHECK(!m&&f==21);*out=make(ov,1,w,h);return 0;}
static GHR clear(void*d,u32 n,const void*r,u32 flags,u32 col,float z,u32 stencil){HOST_CHECK(flags==1&&rt!=native[0]&&ds==dn_depth);return 0;}
typedef u32(*GU0)(void*);typedef GHR(*Gget)(void*,u32,u32*);
#define GVT(o) (*(void***)(o))
static int gu_mirror(void*d,void*src,u32 type,void**out,void*desc){return 0;}
static int gu_mirror_coverage(void*d,void*m,const void*desc,u32 offset,u32 bytes,u32 stride,u32 verts){HOST_CHECK(0);return 0;}
static int de_fog_read(void*d,float*out){(void)d;for(u32 i=0;i<12;i++)out[i]=(float)i;return 1;}
static void*md_lit_ao_shader;static int material_current=1;
static void *world_source_mock,*world_shader_mock;static int world_missing,world_direct_mock;static unsigned wa_draws,wa_skips;
static void wa_free(void){}
static void*native_ao_mock;static int native_missing;
static void*ns_ao_shader(void*d,u32 kind){(void)d;HOST_CHECK(kind>=8&&kind<21);return native_missing?0:native_ao_mock;}
static void*wa_shader(void*d,u32 kind){(void)d;HOST_CHECK(kind>=2&&kind<=7);return world_shader_mock;}
static void*wa_scene(void*d,void*target,int*scene_ok,u32*multi){(void)d;HOST_CHECK(target==rt);*scene_ok=1;*multi=1;if(world_missing)return 0;add(world_source_mock);return world_source_mock;}
static int md_replay_current(void*d){(void)d;return material_current;}
static int md_lit_ao_compile(void*d){(void)d;return md_lit_ao_shader!=0;}
static int rp_mock_fail_live;
static int rp_compile(void*d,void**out,int live){if(live&&rp_mock_fail_live)return 0;*out=make(ov,0,0,0);return 1;}
'''
source=(r/'modules/graphics_packet_snapshot.inc').read_text()+(r/'modules/graphics_material_ao_replay.inc').read_text();source=source[:source.index('static int rp_compile')]+source[source.index('static int rp_one'):]
main=r'''
static GHR draw(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count){HOST_CHECK(inside&&live.rs[23]==3&&!live.rs[14]&&!live.rs[52]&&live.constants[35]==0);if(rt==native[0]){HOST_CHECK(ds==rp_native_depth&&!live.rs[27]&&(live.ps==rp_live_shader||live.ps==md_lit_ao_shader||live.ps==world_shader_mock||live.ps==native_ao_mock)&&live.tex[4]==ao_pending_texture&&live.tex[5]==dn_tex&&live.constants[244]==1&&live.constants[246]==1);if(live.ps==native_ao_mock)HOST_CHECK(!live.tex[6]&&!live.constants[245]);if(live.ps==world_shader_mock){HOST_CHECK(live.rs[168]==7&&!live.rs[28]&&!live.rs[194]);if(world_direct_mock){HOST_CHECK(!live.tex[6]&&!live.constants[245]);for(u32 i=0;i<12;i++)HOST_CHECK(live.constants[300+i]==(float)i);}else HOST_CHECK(live.tex[6]==world_source_mock&&live.constants[245]==1);}HOST_CHECK(base==2&&min==0&&verts==10&&start==10&&count==4&&type==5);draws++;return draws==fail_draw?-1:0;}HOST_CHECK(ds==dn_depth&&base==0&&min==0&&verts==10&&count==4&&type==5&&start==0);HOST_CHECK(live.constants[0]==10||live.constants[0]==20);HOST_CHECK(live.offset==0&&live.stride==36);HOST_CHECK(((O*)live.vb)->length==360&&((O*)live.ib)->length==12);HOST_CHECK(((O*)live.vb)->bytes[0]==(u8)live.constants[0]&&((O*)live.ib)->bytes[0]==2);if(live.tex[4]){HOST_CHECK(live.constants[246]==0&&live.tex[4]==ao_pending_texture&&live.tex[5]==dn_tex&&live.constants[240]==3840&&live.constants[242]==1920);}else HOST_CHECK(!live.tex[5]);draws++;return draws==fail_draw?-1:0;}
int main(void){ov[1]=add;ov[2]=rel;ov[10]=type;ov[12]=desc;bufvt[2]=rel;bufvt[11]=lockbuf;bufvt[12]=unlockbuf;bufvt[13]=bufferdesc;bv[2]=rel;bv[4]=capture;bv[5]=apply;dv[26]=allocvb;dv[27]=allocib;dv[28]=allocrt;dv[37]=setrt;dv[38]=getrt;dv[39]=setds;dv[40]=getds;dv[43]=clear;dv[47]=setvp;dv[48]=getvp;dv[57]=setrs;dv[59]=createblock;dv[65]=settex;dv[69]=setss;dv[82]=draw;dv[100]=setstream;dv[101]=getstream;dv[104]=setib;dv[105]=getib;dv[107]=setps;dv[109]=setconstant;dv[110]=getconstant;
 O*a=make(ov,1,3840,2160),*depth=make(ov,1,3840,2160),*vb=make(bufvt,6,0,0),*ib=make(bufvt,7,0,0),*p=make(ov,0,0,0);dn_depth=make(ov,1,3840,2160);dn_tex=make(ov,3,3840,2160);ao_pending_texture=make(ov,3,1920,1080);native[0]=a;rt=a;ds=depth;live.vb=vb;live.ib=ib;live.ps=p;live.offset=8;live.stride=36;live.constants[35]=2;vb->length=ib->length=1024;vb->d.usage=ib->d.usage=0x200;vp[2]=3840;vp[3]=2160;vp[5]=0x3f800000;int initial=n;
 for(int run=0;run<5;run++){g_frames++;memset(ib->bytes,0,sizeof ib->bytes);for(int k=0;k<512;k++)ib->bytes[k*2]=2;memset(vb->bytes,10,sizeof vb->bytes);live.constants[0]=10;rp_record(&device,5,2,0,10,10,4,0,0);memset(vb->bytes,20,sizeof vb->bytes);live.constants[0]=20;rp_record(&device,5,2,0,10,20,4,0,0);HOST_CHECK(rp_count==2&&vb->refs==1&&ib->refs==1&&rp_bytes==744);vb->d.usage=0x208;rp_record(&device,5,2,0,10,20,4,0,0);vb->d.usage=0x200;HOST_CHECK(rp_count==2&&rp_reject==1);memset(vb->bytes,99,sizeof vb->bytes);memset(ib->bytes,99,sizeof ib->bytes);live.constants[0]=99;State original=live;int before=draws;fail_draw=run?draws+run:0;rp_execute(&device);HOST_CHECK(rp_done==!run&&draws==before+(run?run:4));HOST_CHECK(rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&vb->refs==1&&ib->refs==1&&!rp_count);rp_free();for(int j=initial;j<n;j++)HOST_CHECK(!pool[j].refs);}
 for(int run=0;run<24;run++){u32 gate=0;HOST_CHECK(rp_live_policy(1,1,4,0,15,1,5,6,1,0,&gate)&&gate);HOST_CHECK(!rp_live_policy(1,1,4,0,15,1,2,2,1,0,&gate));HOST_CHECK(!rp_live_policy(1,0,4,0,15,0,2,1,1,0,&gate));g_frames++;ao_pending_frame=g_frames;rp_frame=g_frames;rp_target=a;add(a);rp_native_depth=depth;add(depth);rp_count=2;
 for(int j=0;j<2;j++){struct RPDraw*q=&rp_draw[j];memset(q,0,sizeof(*q));q->state=make(bv,0,0,0);capture(q->state);q->vb=vb;add(vb);q->ib=ib;add(ib);q->base=2;q->verts=10;q->type=5;q->stride=36;q->offset=8;q->start=10;q->count=4;q->alpha_gate=1;q->material=(run>=5&&run<8&&j==0)?(run==7?6:3):((run==3||run==4||run==8)&&j==0);q->world=run>=5&&run<8&&j==0;if(run>=9&&j==0){q->material=run==23?10:run>=12?(u32)(run-2):run==10?9:8;q->world=run!=10;}}
 md_lit_ao_shader=run>=3&&run<5?make(ov,0,0,0):0;material_current=run!=4;
 if(run>=5&&run<8){rp_world_count=1;rp_world_colour_count=run!=7;world_direct_mock=run==7;if(!world_direct_mock)world_source_mock=make(ov,3,3840,2160);world_shader_mock=make(ov,0,0,0);world_missing=run==6;}
 if(run>=9){native_ao_mock=make(ov,0,0,0);native_missing=run==11;rp_world_count=run!=10;rp_world_colour_count=0;rp_mock_fail_live=run==23;}
 State original=live;int before=draws;u32 baked_before=rp_live_baked_draws;fail_draw=(run==1||run==2)?draws+run:0;rp_execute_live(&device);HOST_CHECK(rp_live_baked_draws==baked_before+(run>=12));HOST_CHECK(rp_lit_fault==(run==23));HOST_CHECK(draws==before+((run==4||run==6||run==8||run==11||run==23||run==1)?1:2)&&rp_live_fault==(run==1||run==2)&&!rp_count&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&vb->refs==1&&ib->refs==1);rp_live_free();rp_free();ms_release(&md_lit_ao_shader);ms_release(&world_source_mock);ms_release(&world_shader_mock);ms_release(&native_ao_mock);for(int j=initial;j<n;j++)HOST_CHECK(!pool[j].refs);}
 return 0;}
''' 
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text(head+source+main);subprocess.run(['cc','-std=c99','-O2','-I',str(r),'-I',str(r/'modules'),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('Material AO replay: distinct retained state, immutable copies of dynamic buffers, write-only rejection, equal-depth passes, all four injected draw failures, reference balance, live native-attachment replay and restoration PASS')
