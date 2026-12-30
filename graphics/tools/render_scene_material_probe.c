#define COBJMACROS
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define N 32
#define CHECK(x) do {HRESULT h=(x);if(FAILED(h)){fprintf(stderr,"FAIL %s %08lx\n",#x,(unsigned long)h);exit(2);}}while(0)
#define REQUIRE(x) do {if(!(x)){fprintf(stderr,"FAIL %s\n",#x);exit(2);}}while(0)
static IDirect3DDevice9 *dev;
static IDirect3DSurface9 *readback,*colour,*geometry;
static IDirect3DTexture9 *gt,*ct,*tex[5];
static IDirect3DVertexDeclaration9 *decl;
static pD3DCompile compiler;
static unsigned draws,checks;
static float max_error;
static const float primary[4]={.6f,.4f,.2f,.75f},secondary[4]={.5f,.7f,.9f,.5f},material[4]={.5f,.75f,1,.8f},constant[4]={.7f,.6f,.5f,.4f};
static const float direct[3]={.4f,.45f,.65f},ambient[3]={.2f,.1f,.05f};
static const unsigned base_pixel=0x804080c0, mask_pixel=0x40e02060, layer_pixel=0x6040c020;
static const float zero[4]={0};
static void vc(unsigned n,const float *v,unsigned count){CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev,n,v,count));}
static void policy(float alpha){float p[4]={alpha,0,0,0};CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,61,p,1));}
static void bind_tex(unsigned slot,IDirect3DTexture9*t){CHECK(IDirect3DDevice9_SetTexture(dev,slot,(IDirect3DBaseTexture9*)t));}
static void fill(IDirect3DTexture9*t,unsigned a,unsigned b){D3DLOCKED_RECT l;D3DSURFACE_DESC d;CHECK(IDirect3DTexture9_GetLevelDesc(t,0,&d));CHECK(IDirect3DTexture9_LockRect(t,0,&l,NULL,0));for(unsigned y=0;y<d.Height;y++){DWORD*row=(DWORD*)((char*)l.pBits+y*l.Pitch);for(unsigned x=0;x<d.Width;x++)row[x]=x<d.Width/2?a:b;}CHECK(IDirect3DTexture9_UnlockRect(t,0));}
static IDirect3DTexture9* texture(unsigned width,unsigned height){IDirect3DTexture9*t=NULL;CHECK(IDirect3DDevice9_CreateTexture(dev,width,height,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,NULL));return t;}
static IDirect3DTexture9* target(IDirect3DSurface9**s){IDirect3DTexture9*t=NULL;CHECK(IDirect3DDevice9_CreateTexture(dev,N,N,1,D3DUSAGE_RENDERTARGET,D3DFMT_A32B32G32R32F,D3DPOOL_DEFAULT,&t,NULL));CHECK(IDirect3DTexture9_GetSurfaceLevel(t,0,s));return t;}
static ID3DBlob* compile(const char* file,const char* entry,const char* profile){FILE*f=fopen(file,"rb");REQUIRE(f);REQUIRE(!fseek(f,0,SEEK_END));long n=ftell(f);REQUIRE(n>0);rewind(f);char*s=malloc(n);REQUIRE(s&&fread(s,1,n,f)==(size_t)n);fclose(f);ID3DBlob *code=NULL,*err=NULL;HRESULT h=compiler(s,n,file,NULL,NULL,entry,profile,0,0,&code,&err);if(err){fprintf(stderr,"%.*s",(int)ID3D10Blob_GetBufferSize(err),(char*)ID3D10Blob_GetBufferPointer(err));ID3D10Blob_Release(err);}free(s);if(FAILED(h)){fprintf(stderr,"compile %s %08lx\n",entry,(unsigned long)h);exit(2);}REQUIRE(code);return code;}
static IDirect3DVertexShader9* vs(const char* file,const char* entry){ID3DBlob*b=compile(file,entry,"vs_3_0");IDirect3DVertexShader9*s=NULL;CHECK(IDirect3DDevice9_CreateVertexShader(dev,ID3D10Blob_GetBufferPointer(b),&s));ID3D10Blob_Release(b);return s;}
static IDirect3DPixelShader9* ps(const char* file,const char* entry){ID3DBlob*b=compile(file,entry,"ps_3_0");IDirect3DPixelShader9*s=NULL;CHECK(IDirect3DDevice9_CreatePixelShader(dev,ID3D10Blob_GetBufferPointer(b),&s));ID3D10Blob_Release(b);return s;}
static void draw(IDirect3DSurface9* dst,IDirect3DVertexShader9*v,IDirect3DPixelShader9*p,float alpha){
 float verts[3][24]={0};const float pos[3][4]={{-1,1,.5,1},{3,1,.5,1},{-1,-3,.5,1}};
 for(unsigned i=0;i<3;i++){memcpy(verts[i],pos[i],16);memcpy(verts[i]+4,primary,16);verts[i][7]=alpha;memcpy(verts[i]+8,secondary,16);verts[i][14]=1;verts[i][16]=.25f;verts[i][17]=.5f;verts[i][20]=.75f;verts[i][21]=.5f;}
 CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,dst));CHECK(IDirect3DDevice9_SetVertexDeclaration(dev,decl));CHECK(IDirect3DDevice9_SetVertexShader(dev,v));CHECK(IDirect3DDevice9_SetPixelShader(dev,p));CHECK(IDirect3DDevice9_Clear(dev,0,NULL,D3DCLEAR_TARGET,0,1,0));CHECK(IDirect3DDevice9_BeginScene(dev));CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev,D3DPT_TRIANGLELIST,1,verts,sizeof(verts[0])));CHECK(IDirect3DDevice9_EndScene(dev));++draws;
}
static void expect(const char* name,const char* phase,IDirect3DSurface9* dst,const float *e){CHECK(IDirect3DDevice9_GetRenderTargetData(dev,dst,readback));D3DLOCKED_RECT l;CHECK(IDirect3DSurface9_LockRect(readback,&l,NULL,D3DLOCK_READONLY));float worst=0;for(int y=8;y<24;y++){const float* row=(const float*)((char*)l.pBits+y*l.Pitch);for(int x=8;x<24;x++)for(int k=0;k<4;k++){float v=row[4*x+k],d=fabsf(v-e[k]);if(!isfinite(v)||d>3e-5){fprintf(stderr,"FAIL %s %s (%d,%d,%d) got %.9g expected %.9g\n",name,phase,x,y,k,v,e[k]);exit(1);}if(d>worst)worst=d;++checks;}}CHECK(IDirect3DSurface9_UnlockRect(readback));if(worst>max_error)max_error=worst;printf("PASS %s %s %.7g %.7g %.7g %.7g max=%.7g\n",name,phase,e[0],e[1],e[2],e[3],worst);}
static void receiver(float z){float r[4][4]={{0},{0},{0,0,0,z},{0,0,0,1}};vc(0,&r[0][0],4);}
static void rgba(unsigned p,float*out){out[0]=((p>>16)&255)/255.f;out[1]=((p>>8)&255)/255.f;out[2]=(p&255)/255.f;out[3]=(p>>24)/255.f;}
enum {C1,C2,T1,M_STRICT,INVERTED,TERRAIN,PLAIN_T1,M_CALLBACK,DESERT,NORMAL,NORMAL_T1};
struct Family{const char*name,*nv,*np,*av,*gp,*ap;int mode,scaled;};
static const struct Family families[]={
 {"SceneN","SceneNVS","SceneNPS","NativeNVS","NativeNGeometry","NativeNAO",NORMAL,0},
 {"SceneT1N","SceneT1NVS","SceneT1NPS","NativeT1NVS","NativeT1NGeometry","NativeT1NAO",NORMAL_T1,0},
 {"SceneC1T0","SceneC1T0VS","SceneC1T0PS","BakedC1T0VS","BakedC1T0Geometry","BakedC1T0AO",C1,0},
 {"SceneC2T0","SceneC2T0VS","SceneC2T0PS","BakedC2T0VS","BakedC2T0Geometry","BakedC2T0AO",C2,0},
 {"SceneC1T1","SceneC1T1VS","SceneT1PS","BakedC1T1VS","BakedT1Geometry","BakedT1AO",T1,0},
 {"SceneC2T1","SceneC1T1VS","SceneT1StrictPS","BakedC1T1VS","BakedT1Geometry","BakedT1StrictAO",M_STRICT,0},
 {"SceneC1T2","SceneC1T2VS","SceneInvertedPS","BakedScaledT2VS","BakedC1T0Geometry","BakedInvertedAO",INVERTED,1},
 {"SceneC1T2_Desert","SceneDesertVS","SceneTerrainPS","BakedC1T2VS","BakedT1Geometry","BakedTerrainAO",TERRAIN,0},
 {"SceneC2T2","SceneC2T2VS","SceneTerrainPS","BakedC2T2VS","BakedT1Geometry","BakedTerrainAO",TERRAIN,0},
 {"SceneT1","SceneT1VS","SceneT1PS","BakedT1VS","BakedT1Geometry","BakedT1AO",PLAIN_T1,0},
 {"SceneUserMatCallback","SceneC1T2VS","SceneCallbackPS","BakedScaledT2VS","BakedCallbackGeometry","BakedCallbackAO",M_CALLBACK,1},
 {"SceneUserMatCallback_Desert","SceneDesertCallbackVS","SceneDesertCallbackPS","BakedC1T2VS","BakedCallbackGeometry","BakedCallbackDesertAO",DESERT,0},
 {"SceneC2T1Add","SceneC1T1VS","SceneT1PS","BakedC1T1VS","BakedT1Geometry","BakedT1AO",T1,0}};
static void expected(const struct Family*f,float v,float z,unsigned shadow,unsigned extra,float*out){float b[4],m[4],l[4],c[4];rgba(base_pixel,b);rgba(mask_pixel,m);rgba(layer_pixel,l);memcpy(c,primary,16);if(f->scaled)for(int k=0;k<4;k++)c[k]*=material[k];int mode=f->mode;float visibility=1-.65f*(1-v);float diff=shadow/255.f-z, ed=extra/255.f-z;float pen=(diff<0||(mode!=M_STRICT&&diff==0))?(fmaxf(diff,-1.60000002f)*.666665971f+1)*.08f:0;float ep=ed<=0?(fmaxf(ed,-1.60000002f)*.666665971f+1)*.08f:0;float mult=z>=.850000024f?1-4*pen:1;out[3]=c[3];if(mode==C2)out[3]*=secondary[3];if(mode==T1||mode==M_STRICT||mode==TERRAIN)out[3]*=b[3];if(mode==PLAIN_T1)out[3]=constant[3]*b[3];if(mode==M_CALLBACK||mode==DESERT)out[3]*=m[3];if(mode==NORMAL||mode==NORMAL_T1)out[3]=.9f*(mode==NORMAL_T1?b[3]:1);for(int k=0;k<3;k++){float a=c[k];switch(mode){case C2:a*=secondary[k];break;case T1:case M_STRICT:a*=b[k];break;case INVERTED:a*=constant[3]*(1-l[3])*b[k];break;case TERRAIN:a*=b[k]*(1-l[3])+l[k]*l[3];break;case PLAIN_T1:a=constant[k]*b[k];break;case M_CALLBACK:a*=b[k]*m[3];break;case DESERT:a*=b[k];break;case NORMAL:case NORMAL_T1:a=direct[k]+ambient[k]*v;if(mode==NORMAL_T1)a*=b[k];out[k]=a-pen-3*(mode==NORMAL?ep:pen);continue;default:break;}out[k]=(a*visibility+(mode==DESERT?l[k]:0))*mult;}}
static void run_world_probe(void){
 IDirect3DVertexShader9* av=vs("src/vs_flat.hlsl","BakedC1T0VS"); IDirect3DPixelShader9* gp=ps("src/ao_flat.hlsl","BakedC1T0Geometry");
 receiver(.9f);draw(geometry,av,gp,primary[3]);const float g[4]={1,1,1,.75};expect("world","geometry",geometry,g);CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,colour));bind_tex(5,gt);fill(tex[4],0xff000000,0xff000000);
 for(unsigned i=0;i<2;i++){const char* file=i?"src/world_vector.hlsl":"src/world_old.hlsl";IDirect3DPixelShader9* p=ps(file,"Probe");policy(0);draw(colour,av,p,.75f);CHECK(IDirect3DDevice9_GetRenderTargetData(dev,colour,readback));D3DLOCKED_RECT r;CHECK(IDirect3DSurface9_LockRect(readback,&r,NULL,D3DLOCK_READONLY));const float*v=(const float*)((char*)r.pBits+16*r.Pitch)+64;printf("world %s RGBA %.8g %.8g %.8g %.8g\n",file,v[0],v[1],v[2],v[3]);float observed_alpha=v[3];CHECK(IDirect3DSurface9_UnlockRect(readback));if(!i){/* Record either compatibility result; native compilers need not reproduce the Wine bug. */const float expected_world[4]={.21,.14,.07,.75};expect("world legacy",observed_alpha==0?"unexpected discard":"admitted",colour,observed_alpha==0?zero:expected_world);}if(i){const float e[4]={.21,.14,.07,.75};expect("world vector","gate disabled",colour,e);policy(1);draw(colour,av,p,.75);expect("world vector","alpha reject",colour,zero);draw(colour,av,p,1);const float eo[4]={.21,.14,.07,1};expect("world vector","opaque admit",colour,eo);float pol[4]={0,1,0,0};CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,61,pol,1));draw(colour,av,p,.75);expect("world vector","edge gate interior",colour,e);fill(tex[4],0xffffffff,0xffffffff);draw(colour,av,p,.75);expect("world vector","neutral discard",colour,zero);}IDirect3DPixelShader9_Release(p);}
 CHECK(IDirect3DDevice9_SetVertexShader(dev,NULL));CHECK(IDirect3DDevice9_SetPixelShader(dev,NULL));IDirect3DVertexShader9_Release(av);IDirect3DPixelShader9_Release(gp);
}
int main(int argc,char**argv){
 REQUIRE(argc==1||(argc==2&&!strcmp(argv[1],"world")));setvbuf(stdout,NULL,_IONBF,0);HMODULE dll=LoadLibraryA("d3d9.dll"),comp=LoadLibraryA("d3dcompiler_47.dll");REQUIRE(dll&&comp);compiler=(pD3DCompile)GetProcAddress(comp,"D3DCompile");REQUIRE(compiler);IDirect3D9* (WINAPI *create)(UINT)=(void*)GetProcAddress(dll,"Direct3DCreate9");REQUIRE(create);IDirect3D9*d=create(D3D_SDK_VERSION);REQUIRE(d);HWND w=CreateWindowExA(0,"STATIC","PSU material probe",WS_OVERLAPPEDWINDOW,0,0,128,128,NULL,NULL,GetModuleHandleA(NULL),NULL);REQUIRE(w);D3DPRESENT_PARAMETERS pp={0};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=w;pp.BackBufferWidth=N;pp.BackBufferHeight=N;pp.BackBufferFormat=D3DFMT_UNKNOWN;pp.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;CHECK(IDirect3D9_CreateDevice(d,0,D3DDEVTYPE_HAL,w,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&dev));
 const D3DVERTEXELEMENT9 elements[]={{0,0,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_POSITION,0},{0,16,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_COLOR,0},{0,32,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_COLOR,1},{0,48,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_NORMAL,0},{0,64,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TEXCOORD,0},{0,80,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_TEXCOORD,1},D3DDECL_END()};CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev,elements,&decl));
 ct=target(&colour);gt=target(&geometry);CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(dev,N,N,D3DFMT_A32B32G32R32F,D3DPOOL_SYSTEMMEM,&readback,NULL));for(unsigned i=0;i<5;i++){tex[i]=texture(i==4?N/2:8,i==4?N/2:8);bind_tex(i,tex[i]);}for(int i=0;i<=5;i++){CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_MINFILTER,D3DTEXF_POINT));CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_MAGFILTER,D3DTEXF_POINT));CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP));CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP));}
 CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_CULLMODE,D3DCULL_NONE));CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_ZENABLE,FALSE));CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_ALPHABLENDENABLE,FALSE));CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_ALPHATESTENABLE,FALSE));
 const float eye[4]={1,1,1,0},rows[4][4]={{0,0,0,.5},{0,0,0,.5},{0},{0,0,0,1}},identity[4][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}},grid[4]={N,N,N/2,N/2};vc(4,&rows[0][0],4);vc(12,&identity[0][0],4);vc(16,&identity[0][0],3);vc(190,eye,1);vc(28,material,1);vc(29,constant,1);vc(33,zero,1);const float l0[4]={.2,.3,.4,.8},l1[4]={.1,.05,.15,.1},cl[4]={.1,.1,.1,9},am[4]={.2,.1,.05,8},dir[4]={0,0,-1,0};vc(39,l0,1);vc(41,cl,1);vc(43,dir,1);vc(46,l1,1);vc(48,am,1);vc(50,dir,1);CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,60,grid,1));fill(tex[0],base_pixel,mask_pixel);fill(tex[1],layer_pixel,layer_pixel);
 if(argc==2)run_world_probe();else {
 for(unsigned i=0;i<sizeof(families)/sizeof(families[0]);i++){const struct Family*f=&families[i];IDirect3DVertexShader9*nv=vs("src/native_scene_vertex.hlsl",f->nv),*av=vs("src/vs_flat.hlsl",f->av);IDirect3DPixelShader9*np=ps("src/native_scene_material.hlsl",f->np),*gp=ps("src/ao_flat.hlsl",f->gp),*ap=ps("src/ao_flat.hlsl",f->ap);float e[4];policy(0);receiver(.9f);fill(tex[2],0xffffffff,0xffffffff);fill(tex[3],0xffffffff,0xffffffff);expected(f,1,.9f,255,255,e);draw(colour,nv,np,primary[3]);expect(f->name,"neutral",colour,e);
 bind_tex(5,NULL);draw(geometry,av,gp,primary[3]);float g[4]={1,1,1,e[3]};expect(f->name,"geometry",geometry,g);CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,colour));bind_tex(5,gt);
 for(unsigned v=0;v<3;v++){unsigned a=v==0?0:v==1?128:255;fill(tex[4],0xff000000u|a*0x10101u,0xff000000u|a*0x10101u);expected(f,a/255.f,.9f,255,255,e);draw(colour,av,ap,primary[3]);expect(f->name,"AO",colour,e);}
 receiver(1);fill(tex[2],0xff808080,0xff808080);expected(f,1,1,255,128,e);draw(colour,nv,np,primary[3]);expect(f->name,"shadow equality",colour,e);draw(colour,av,ap,primary[3]);expect(f->name,"AO shadow equality",colour,e);
 policy(1);draw(colour,av,ap,primary[3]);expect(f->name,"alpha reject",colour,zero);policy(0);
 bind_tex(5,NULL);CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,geometry));CHECK(IDirect3DDevice9_Clear(dev,0,NULL,D3DCLEAR_TARGET,D3DCOLOR_ARGB(255,128,128,255),1,0));CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,colour));bind_tex(5,gt);draw(colour,av,ap,primary[3]);expect(f->name,"normal reject",colour,zero);
 CHECK(IDirect3DDevice9_SetVertexShader(dev,NULL));CHECK(IDirect3DDevice9_SetPixelShader(dev,NULL));IDirect3DVertexShader9_Release(nv);IDirect3DVertexShader9_Release(av);IDirect3DPixelShader9_Release(np);IDirect3DPixelShader9_Release(gp);IDirect3DPixelShader9_Release(ap);}
 printf("PASS %u families, %u draws, %u components, max=%.9g\n",(unsigned)(sizeof(families)/sizeof(families[0])),draws,checks,max_error);}
 for(unsigned i=0;i<6;i++)bind_tex(i,NULL);for(unsigned i=0;i<5;i++)IDirect3DTexture9_Release(tex[i]);IDirect3DVertexDeclaration9_Release(decl);IDirect3DSurface9_Release(readback);IDirect3DSurface9_Release(colour);IDirect3DSurface9_Release(geometry);IDirect3DTexture9_Release(ct);IDirect3DTexture9_Release(gt);IDirect3DDevice9_Release(dev);DestroyWindow(w);IDirect3D9_Release(d);return 0;}
