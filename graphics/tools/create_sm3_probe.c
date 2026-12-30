#define COBJMACROS
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
 HMODULE dll=LoadLibraryA("d3d9.dll"); if(!dll){printf("LOAD D3D9 fail %lu\n",GetLastError());return 2;} IDirect3D9* (WINAPI *create)(UINT)=(void*)GetProcAddress(dll,"Direct3DCreate9");if(!create)return 2;
 IDirect3D9*d=create(D3D_SDK_VERSION);if(!d){puts("Direct3DCreate9 failed");return 2;}
 D3DADAPTER_IDENTIFIER9 a={0};HRESULT h=IDirect3D9_GetAdapterIdentifier(d,0,0,&a);printf("adapter hr=%08lx %s %s\n",(unsigned long)h,a.Description,a.Driver);
 D3DCAPS9 c={0};h=IDirect3D9_GetDeviceCaps(d,0,D3DDEVTYPE_HAL,&c);printf("caps hr=%08lx VS=%08lx PS=%08lx slots=%lu vs_slots=%lu vs_const=%lu temps=%lu/%lu\n",(unsigned long)h,(unsigned long)c.VertexShaderVersion,(unsigned long)c.PixelShaderVersion,(unsigned long)c.MaxPixelShader30InstructionSlots,(unsigned long)c.MaxVertexShader30InstructionSlots,(unsigned long)c.MaxVertexShaderConst,(unsigned long)c.VS20Caps.NumTemps,(unsigned long)c.PS20Caps.NumTemps);
 HWND w=CreateWindowExA(0,"STATIC","PSU SM3 probe",WS_OVERLAPPEDWINDOW,0,0,128,128,NULL,NULL,GetModuleHandleA(NULL),NULL);if(!w){printf("window fail %lu\n",GetLastError());return 2;}
 D3DPRESENT_PARAMETERS p={0};p.Windowed=TRUE;p.SwapEffect=D3DSWAPEFFECT_DISCARD;p.hDeviceWindow=w;p.BackBufferWidth=64;p.BackBufferHeight=64;p.BackBufferFormat=D3DFMT_UNKNOWN;p.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;IDirect3DDevice9*dev=NULL;
 h=IDirect3D9_CreateDevice(d,0,D3DDEVTYPE_HAL,w,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&p,&dev);printf("CreateDevice hr=%08lx\n",(unsigned long)h);if(FAILED(h)||!dev)return 3;
 int failures=0;for(int i=1;i<argc;i++){FILE*f=fopen(argv[i],"rb");if(!f){++failures;continue;}fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);DWORD*b=malloc(n);if(n<8||n%4||fread(b,1,n,f)!=(size_t)n){++failures;fclose(f);free(b);continue;}fclose(f);if(b[0]==0xffff0300){IDirect3DPixelShader9* s=NULL;h=IDirect3DDevice9_CreatePixelShader(dev,b,&s);if(s)IDirect3DPixelShader9_Release(s);}else if(b[0]==0xfffe0300){IDirect3DVertexShader9*s=NULL;h=IDirect3DDevice9_CreateVertexShader(dev,b,&s);if(s)IDirect3DVertexShader9_Release(s);}else h=E_INVALIDARG;printf("shader %s hr=%08lx\n",argv[i],(unsigned long)h);failures+=FAILED(h);free(b);}
 IDirect3DDevice9_Release(dev);DestroyWindow(w);IDirect3D9_Release(d);return failures?1:0;
}
