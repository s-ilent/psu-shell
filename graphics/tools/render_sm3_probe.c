#define COBJMACROS
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define N 64
#define CHECK(x) do { HRESULT h_=(x); if(FAILED(h_)){fprintf(stderr,"FAIL %s: %08lx\n",#x,(unsigned long)h_);exit(2);} }while(0)
#define REQUIRE(x) do {if(!(x)){fprintf(stderr,"FAIL %s\n",#x);exit(2);}}while(0)
static IDirect3DDevice9 *dev;
static IDirect3DSurface9 *readback;
static IDirect3DVertexDeclaration9 *decl;
static float pixels[N*N][4];
static DWORD* load(const char* path){FILE*f=fopen(path,"rb");REQUIRE(f);REQUIRE(!fseek(f,0,SEEK_END));long n=ftell(f);REQUIRE(n>=8&&!(n%4));rewind(f);DWORD*b=malloc(n);REQUIRE(b&&fread(b,1,n,f)==(size_t)n);fclose(f);return b;}
static IDirect3DVertexShader9* vs(const char* path){DWORD*b=load(path);IDirect3DVertexShader9*s=NULL;CHECK(IDirect3DDevice9_CreateVertexShader(dev,b,&s));free(b);return s;}
static IDirect3DPixelShader9* ps(const char* path){DWORD*b=load(path);IDirect3DPixelShader9*s=NULL;CHECK(IDirect3DDevice9_CreatePixelShader(dev,b,&s));free(b);return s;}
static IDirect3DTexture9* target(IDirect3DSurface9**s){IDirect3DTexture9*t=NULL;CHECK(IDirect3DDevice9_CreateTexture(dev,N,N,1,D3DUSAGE_RENDERTARGET,D3DFMT_A32B32G32R32F,D3DPOOL_DEFAULT,&t,NULL));CHECK(IDirect3DTexture9_GetSurfaceLevel(t,0,s));return t;}
static IDirect3DTexture9* constant_tex(int width,int height){IDirect3DTexture9*t=NULL;CHECK(IDirect3DDevice9_CreateTexture(dev,width,height,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,NULL));return t;}
static void fill(IDirect3DTexture9*t,int w,int h,unsigned v){D3DLOCKED_RECT l;CHECK(IDirect3DTexture9_LockRect(t,0,&l,NULL,0));for(int y=0;y<h;y++){DWORD*row=(DWORD*)((char*)l.pBits+y*l.Pitch);for(int x=0;x<w;x++)row[x]=0xff000000u|(v<<16)|(v<<8)|v;}CHECK(IDirect3DTexture9_UnlockRect(t,0));}
static void draw(IDirect3DSurface9* dst,IDirect3DVertexShader9*v,IDirect3DPixelShader9*p,float alpha){
 const float verts[3][8]={{-1,1,.5,1,.6,.4,.2,alpha},{3,1,.5,1,.6,.4,.2,alpha},{-1,-3,.5,1,.6,.4,.2,alpha}};
 CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,dst));CHECK(IDirect3DDevice9_SetVertexDeclaration(dev,decl));CHECK(IDirect3DDevice9_SetVertexShader(dev,v));CHECK(IDirect3DDevice9_SetPixelShader(dev,p));CHECK(IDirect3DDevice9_Clear(dev,0,NULL,D3DCLEAR_TARGET,0,1,0));CHECK(IDirect3DDevice9_BeginScene(dev));CHECK(IDirect3DDevice9_DrawPrimitiveUP(dev,D3DPT_TRIANGLELIST,1,verts,sizeof(verts[0])));CHECK(IDirect3DDevice9_EndScene(dev));CHECK(IDirect3DDevice9_GetRenderTargetData(dev,dst,readback));D3DLOCKED_RECT l;CHECK(IDirect3DSurface9_LockRect(readback,&l,NULL,D3DLOCK_READONLY));for(int y=0;y<N;y++)memcpy(&pixels[y*N],(char*)l.pBits+y*l.Pitch,N*16);CHECK(IDirect3DSurface9_UnlockRect(readback));
}
static unsigned checks;
static void expect(const char* name,const float* e,float tolerance){float worst=0;for(int y=16;y<48;y++)for(int x=16;x<48;x++)for(int k=0;k<4;k++){float v=pixels[y*N+x][k];float d=fabsf(v-e[k]);if(!isfinite(v)||d>tolerance){fprintf(stderr,"FAIL %s (%d,%d,%d) got %.9g expected %.9g\n",name,x,y,k,v,e[k]);exit(1);}if(d>worst)worst=d;checks++;}printf("PASS %s rgba=%.6f %.6f %.6f %.6f max_error=%.8g\n",name,e[0],e[1],e[2],e[3],worst);}
static void receiver(float z){float r[4][4]={{0},{0},{0,0,0,z},{0,0,0,1}};CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev,0,&r[0][0],4));}
int main(void){
 HMODULE dll=LoadLibraryA("d3d9.dll");REQUIRE(dll);IDirect3D9* (WINAPI *create)(UINT)=(void*)GetProcAddress(dll,"Direct3DCreate9");REQUIRE(create);IDirect3D9*d=create(D3D_SDK_VERSION);REQUIRE(d);HWND w=CreateWindowExA(0,"STATIC","PSU SM3 render probe",WS_OVERLAPPEDWINDOW,0,0,128,128,NULL,NULL,GetModuleHandleA(NULL),NULL);REQUIRE(w);
 D3DPRESENT_PARAMETERS pp={0};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.hDeviceWindow=w;pp.BackBufferWidth=N;pp.BackBufferHeight=N;pp.BackBufferFormat=D3DFMT_UNKNOWN;pp.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;CHECK(IDirect3D9_CreateDevice(d,0,D3DDEVTYPE_HAL,w,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&dev));
 const D3DVERTEXELEMENT9 elements[]={{0,0,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_POSITION,0},{0,16,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_COLOR,0},D3DDECL_END()};CHECK(IDirect3DDevice9_CreateVertexDeclaration(dev,elements,&decl));
 IDirect3DSurface9 *colour=NULL,*geometry=NULL;IDirect3DTexture9 *ct=target(&colour),*gt=target(&geometry);CHECK(IDirect3DDevice9_CreateOffscreenPlainSurface(dev,N,N,D3DFMT_A32B32G32R32F,D3DPOOL_SYSTEMMEM,&readback,NULL));
 IDirect3DTexture9 *shadow=constant_tex(8,8),*ao=constant_tex(N/2,N/2);CHECK(IDirect3DDevice9_SetTexture(dev,3,(IDirect3DBaseTexture9*)shadow));CHECK(IDirect3DDevice9_SetTexture(dev,4,(IDirect3DBaseTexture9*)ao));for(int i=3;i<=5;i++){CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_MINFILTER,D3DTEXF_POINT));CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_MAGFILTER,D3DTEXF_POINT));CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP));CHECK(IDirect3DDevice9_SetSamplerState(dev,i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP));}
 CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_CULLMODE,D3DCULL_NONE));CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_ZENABLE,FALSE));CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_ALPHABLENDENABLE,FALSE));CHECK(IDirect3DDevice9_SetRenderState(dev,D3DRS_ALPHATESTENABLE,FALSE));
 const float eye[4]={1,1,1,0}, rows[4][4]={{0,0,0,.5},{0,0,0,.5},{0},{0,0,0,1}},identity[4][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}},grid[4]={N,N,N/2,N/2};float policy[4]={0};CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev,4,&rows[0][0],4));CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev,12,&identity[0][0],4));CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev,190,eye,1));CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,60,grid,1));CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,61,policy,1));
 IDirect3DVertexShader9 *oldv=vs("reference_vs.bin"),*newv=vs("bin/SceneC1T0VS.bin"),*aug=vs("bin/BakedC1T0VS.bin");IDirect3DPixelShader9 *oldp=ps("reference_ps.bin"),*newp=ps("bin/SceneC1T0PS.bin"),*geom=ps("bin/BakedC1T0Geometry.bin"),*aop=ps("bin/BakedC1T0AO.bin");
 const unsigned depth[]={255,128,0,128};const float rz[]={.9f,128.f/255.f,.9f,.7f};float base[4]={.6,.4,.2,.75};
 for(unsigned i=0;i<4;i++){fill(shadow,8,8,depth[i]);receiver(rz[i]);float diff=depth[i]/255.f-rz[i];float pen=diff<=0?(fmaxf(diff,-1.60000002f)*.666665971f+1)*.0799999982f:0;float mult=rz[i]>=.850000024f?1-4*pen:1;float e[4]={base[0]*mult,base[1]*mult,base[2]*mult,base[3]};draw(colour,oldv,oldp,base[3]);expect("generated reference",e,2e-5);float sample[4];memcpy(sample,pixels[32*N+32],16);draw(colour,newv,newp,base[3]);expect("shared neutral",sample,2e-5);}
 receiver(.9f);fill(shadow,8,8,255);draw(geometry,aug,geom,base[3]);const float g[4]={1,1,1,.75};expect("geometry",g,2e-5);CHECK(IDirect3DDevice9_SetRenderTarget(dev,0,colour));CHECK(IDirect3DDevice9_SetTexture(dev,5,(IDirect3DBaseTexture9*)gt));
 for(unsigned v=0;v<=256;v+=128){unsigned value=v>255?255:v;fill(ao,N/2,N/2,value);float vis=1-.65f*(1-value/255.f);float e[4]={base[0]*vis,base[1]*vis,base[2]*vis,base[3]};draw(colour,aug,aop,base[3]);expect("AO visibility",e,2e-5);}
 policy[0]=1;CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,61,policy,1));draw(colour,aug,aop,base[3]);const float zero[4]={0,0,0,0};expect("alpha reject",zero,1e-6);draw(colour,aug,aop,1.0f);const float opaque[4]={.6,.4,.2,1};expect("alpha admit",opaque,2e-5);
 policy[0]=0;CHECK(IDirect3DDevice9_SetPixelShaderConstantF(dev,61,policy,1));float shifted[4]={1,1,2,0};CHECK(IDirect3DDevice9_SetVertexShaderConstantF(dev,190,shifted,1));draw(colour,aug,aop,base[3]);expect("geometry depth reject",zero,1e-6);
 printf("PASS %u component comparisons (32x32 interior per draw)\n",checks);
 IDirect3DDevice9_SetTexture(dev,3,NULL);IDirect3DDevice9_SetTexture(dev,4,NULL);IDirect3DDevice9_SetTexture(dev,5,NULL);IDirect3DDevice9_SetVertexShader(dev,NULL);IDirect3DDevice9_SetPixelShader(dev,NULL);IDirect3DVertexShader9_Release(oldv);IDirect3DVertexShader9_Release(newv);IDirect3DVertexShader9_Release(aug);IDirect3DPixelShader9_Release(oldp);IDirect3DPixelShader9_Release(newp);IDirect3DPixelShader9_Release(geom);IDirect3DPixelShader9_Release(aop);IDirect3DVertexDeclaration9_Release(decl);IDirect3DSurface9_Release(readback);IDirect3DSurface9_Release(colour);IDirect3DSurface9_Release(geometry);IDirect3DTexture9_Release(ct);IDirect3DTexture9_Release(gt);IDirect3DTexture9_Release(shadow);IDirect3DTexture9_Release(ao);IDirect3DDevice9_Release(dev);DestroyWindow(w);IDirect3D9_Release(d);return 0;
}
