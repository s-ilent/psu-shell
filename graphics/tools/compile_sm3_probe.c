#define COBJMACROS
#include <windows.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
 if(argc<5||argc>7){fprintf(stderr,"usage: compile source entry profile output [--fog] [--pixel-light]\n");return 2;}
 D3D_SHADER_MACRO defines[3]={{NULL,NULL},{NULL,NULL},{NULL,NULL}};
 unsigned count=0,fog=0,pixel=0;
 for(int i=5;i<argc;i++){
    if(!strcmp(argv[i],"--fog")&&!fog){defines[count++]=(D3D_SHADER_MACRO){"PSU_NATIVE_TABLE_FOG","1"};fog=1;}
    else if(!strcmp(argv[i],"--pixel-light")&&!pixel){defines[count++]=(D3D_SHADER_MACRO){"PSU_NATIVE_PIXEL_LIGHT","1"};pixel=1;}
    else return 2;
 }
 FILE *f=fopen(argv[1],"rb");if(!f){perror(argv[1]);return 2;}fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);char *s=malloc(n+1);if(fread(s,1,n,f)!=(size_t)n)return 2;fclose(f);s[n]=0;
 ID3DBlob *code=NULL,*err=NULL;HMODULE dll=LoadLibraryA("d3dcompiler_47.dll"); if(!dll)return 3; pD3DCompile compiler=(pD3DCompile)GetProcAddress(dll,"D3DCompile"); if(!compiler)return 3; HRESULT hr=compiler(s,n,argv[1],count?defines:NULL,NULL,argv[2],argv[3],0,0,&code,&err);
 if(err){fprintf(stderr,"%.*s",(int)ID3D10Blob_GetBufferSize(err),(char*)ID3D10Blob_GetBufferPointer(err));ID3D10Blob_Release(err);}
 if(FAILED(hr)||!code){fprintf(stderr,"FAILED 0x%08lx\n",(unsigned long)hr);return 1;}
 size_t len=ID3D10Blob_GetBufferSize(code);f=fopen(argv[4],"wb");if(!f||fwrite(ID3D10Blob_GetBufferPointer(code),1,len,f)!=len)return 2;fclose(f);ID3D10Blob_Release(code);free(s);printf("PASS %s %s %zu bytes\n",argv[2],argv[3],len);return 0;
}
