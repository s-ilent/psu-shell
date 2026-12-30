"""Exercise the actual AO capture executor using the existing D3D9 mock.
Shader creation is stubbed; GPU HLSL compilation remains a runtime gate."""
from pathlib import Path
import tempfile,subprocess,json
r=Path(__file__).resolve().parent
s=(r/'modules/ao_source.inc').read_text().splitlines()[2:]
assert ''.join(json.loads(x.rstrip(';')) for x in s)==(r/'shaders/post/ambient_occlusion.hlsl').read_text()
head=(r/'test_bloom_live.py').read_text().split("src=r'''",1)[1].split('static GHR draw(',1)[0]
head=head.replace('inside=1,resolve_count','inside=0,resolve_count').replace('static GHR begin(void*d){HOST_CHECK(!inside);inside=1;return 0;}','static int fail_begin;static GHR begin(void*d){HOST_CHECK(!inside);if(fail_begin)return -1;inside=1;return 0;}')
head=head.replace('constants[12]','constants[16]').replace('n==3','n==4').replace('c,48','c,64').replace('fmt==test_format','(fmt==21||fmt==113)').replace('pool[100]','pool[512]').replace('t->surface=make(ov,1,w,h);*out=t;', 't->surface=make(ov,1,w,h);t->surface->d.format=fmt;*out=t;')
head+=r''' 
static struct{u32 active;}g_capture_modes={1};static u32 g_ao_phases=2,live_mode;static int gp_live_active(void){return live_mode;}
static u32 pl_debug=2,dn_fault,dn_draws=405,dn_frame=1,dn_w=3840,dn_h=2160,dn_projection_valid=1,g_ao_ok;
static void *dn_tex,*dn_dev;static float dn_projection[16]={2,0,0,0,0,3,0,0,0,0,-1,-1,0,0,-1,0};
static char g_ao_paths[2][360]={"raw.png","filtered.png"};
static int de_projection(const float*m,float*p){p[2]=m[11];return m[0]>0&&m[5]>0;}
typedef GHR(*GSaveSurface)(const char*,u32,void*,const void*,const void*);
static HANDLE GetModuleHandleA(const char*p){return 0;}
static void DeleteFileA(const char*p){}
static int ao_compile(void*d,void**sh){for(int i=0;i<5;i++)sh[i]=make(ov,0,0,0);return 1;}
'''
source=(r/'modules/graphics_ao_capture.inc').read_text();source=source[source.index('static void ao_error'):source.index('static int ao_compile')]+source[source.index('static int ao_states'):]
main=r'''
static void *last_raw,*compact_surface; static int pass_index;
static GHR draw(void*d,u32 type,u32 count,const void*verts,u32 stride){const GBVertex*q=verts;
 HOST_CHECK(inside&&type==5&&count==2&&stride==sizeof(GBVertex)&&!ds&&rt!=native[0]);
 HOST_CHECK(vp[2]==1920&&vp[3]==1080&&live.fvf==0x102&&live.ss[0][5]==1&&live.ss[0][6]==1);
 HOST_CHECK(live.constants[0]==1920&&live.constants[1]==1080&&live.constants[4]==2&&live.constants[5]==3&&live.constants[6]==-1&&live.constants[7]==8&&live.constants[8]==.75f&&live.constants[10]==3840&&live.constants[11]==2160);
 HOST_CHECK(q[0].x<-1&&q[0].y>1&&q[3].u==1&&q[3].v==1);
 HOST_CHECK(!live.rs[7]&&!live.rs[14]&&!live.rs[15]&&!live.rs[27]&&!live.rs[194]&&live.rs[168]==15);
 if(live.tex[0]==dn_tex){HOST_CHECK(!live.tex[1]&&((O*)rt)->d.format==113);compact_surface=rt;pass_index=-1;draws++;live.vb=0;live.offset=live.stride=0;return draws==fail_draw?-1:0;}
 HOST_CHECK(live.tex[0]&&((O*)live.tex[0])->surface==compact_surface&&compact_surface!=rt);
 if(!live.tex[1]){HOST_CHECK(pass_index==-1);pass_index=0;HOST_CHECK(live.constants[12]==0);}
 else {pass_index++;HOST_CHECK(((O*)live.tex[1])->surface==last_raw&&last_raw!=rt);}
 u32 phases=live_mode?g_ao_phases:4; if(pass_index<phases){HOST_CHECK(live.constants[12]==pass_index&&live.constants[13]==(float)pass_index/phases&&live.constants[14]==(float)((pass_index*3)%phases)/phases&&live.constants[15]==1.0f/(pass_index+1));}
 else HOST_CHECK(pass_index==phases);
 HOST_CHECK(((O*)rt)->d.format==((pass_index+1<phases||(live_mode&&pass_index==phases))?113:21));
 last_raw=rt;
 draws++;live.vb=0;live.offset=live.stride=0;return draws==fail_draw?-1:0;
}
int main(void){ov[1]=add;ov[2]=rel;ov[10]=type;ov[12]=desc;ov[18]=surface;bv[2]=rel;bv[4]=capture;bv[5]=apply;dv[23]=createtex;dv[41]=begin;dv[42]=end;dv[37]=setrt;dv[38]=getrt;dv[39]=setds;dv[40]=getds;dv[47]=setvp;dv[48]=getvp;dv[57]=setrs;dv[59]=createblock;dv[65]=settex;dv[69]=setss;dv[83]=draw;dv[89]=setfvf;dv[92]=setvs;dv[100]=setstream;dv[101]=getstream;dv[107]=setps;dv[109]=setconstant;
 O*a=make(ov,1,3840,2160),*depth=make(ov,1,3840,2160),*vb=make(ov,1,0,0),*u=make(ov,3,64,64),*geom=make(ov,3,3840,2160);u->surface=make(ov,1,64,64);geom->surface=make(ov,1,3840,2160);geom->surface->d.format=113;native[0]=a;rt=a;ds=depth;dn_tex=geom;dn_dev=&device;live.vb=vb;live.tex[0]=u;live.offset=8;live.stride=36;live.rs[7]=live.rs[14]=live.rs[15]=1;live.fvf=0x142;vp[2]=3840;vp[3]=2160;vp[5]=0x3f800000;State original=live;u32 originalvp[6];memcpy(originalvp,vp,sizeof(vp));int initial=n;
 ao_capture(&device);HOST_CHECK(draws==6&&!inside&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));for(int i=initial;i<n;i++)HOST_CHECK(!pool[i].refs);
 for(int i=1;i<=6;i++){int before=draws;fail_draw=draws+i;ao_capture(&device);HOST_CHECK(draws==before+i&&!inside&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));for(int j=initial;j<n;j++)HOST_CHECK(!pool[j].refs);}
 fail_begin=1;int count=draws;ao_capture(&device);HOST_CHECK(draws==count&&!inside&&rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live)));for(int i=initial;i<n;i++)HOST_CHECK(!pool[i].refs);
 fail_begin=0;fail_draw=0;inside=1;int native_before=draws;int saved_n=n;
 HOST_CHECK(ao_execute(&device,1)&&inside&&draws==native_before+6&&ao_pending_frame==g_frames&&ao_pending[0]&&ao_pending[1]);
 HOST_CHECK(rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));
 inside=0;ao_capture(&device);HOST_CHECK(draws==native_before+6&&!inside&&!ao_pending[0]&&!ao_pending[1]);for(int j=saved_n;j<n;j++)HOST_CHECK(!pool[j].refs);
 for(int i=1;i<=6;i++){int before=draws;inside=1;fail_draw=draws+i;HOST_CHECK(!ao_execute(&device,1)&&inside&&draws==before+i);HOST_CHECK(rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live))&&!memcmp(vp,originalvp,sizeof(vp)));inside=0;for(int j=initial;j<n;j++)HOST_CHECK(!pool[j].refs);}
 g_capture_modes.active=0;live_mode=1;inside=1;fail_draw=0;for(u32 phase=1;phase<=4;phase*=2){g_ao_phases=phase;int before=draws;HOST_CHECK(ao_execute(&device,1)&&draws==before+phase+2);ao_release_pending();HOST_CHECK(rt==a&&ds==depth&&!memcmp(&live,&original,sizeof(live)));}ao_live_free();for(int j=initial;j<n;j++)HOST_CHECK(!pool[j].refs);inside=0;live_mode=0;g_capture_modes.active=1;
 count=draws;dn_projection_valid=2;int before=n;ao_capture(&device);HOST_CHECK(draws==count&&n==before);return 0;}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'t.c').write_text(head+source+main);subprocess.run(['cc','-std=c99','-O2','-I',str(r),str(p/'t.c'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
print('AO capture: pass order, no feedback, balanced scenes, native-scene execution and deferred export, projection gate, restoration, failure and reference balance PASS')
