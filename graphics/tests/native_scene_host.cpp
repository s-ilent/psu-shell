// Host-only shim for the actual HLSL body, not a shader compiler.
#include <cassert>
#include <cstdio>
#include <vector>
using float2 = float __attribute__((ext_vector_type(2)));
using float3 = float __attribute__((ext_vector_type(3)));
using float4 = float __attribute__((ext_vector_type(4)));
using sampler2D = int;
static float4 make4(float a,float b,float c,float d){return {a,b,c,d};}
static float4 make4(float3 a,float b){return {a.x,a.y,a.z,b};}
static float max(float a,float b){return a>b?a:b;}
static float3 lerp(float3 a,float3 b,float t){return t*b+(1.f-t)*a;}
struct Tap {int slot,projected;float x,y;};
static std::vector<Tap> taps;
static int mode;
static float4 oracle(int s,float2 uv){
    float4 r;
    for(int k=0;k<4;++k)r[k]=uv.x*(float)(k+1)+uv.y*(float)(3-k)+(float)s*.375f-(float)k*.25f;
    if(mode && s>=2)r.x=.9f;
    return r;
}
static float4 tex2D(sampler2D s,float2 uv){taps.push_back({s,0,uv.x,uv.y});return oracle(s,uv);}
static float4 tex2Dproj(sampler2D s,float4 uv){float2 p=uv.xy/uv.w;taps.push_back({s,1,p.x,p.y});return oracle(s,p);}
#define float4(...) make4(__VA_ARGS__)
#include "native_scene_host.inc"
#undef float4
static void read4(float4& v){for(int i=0;i<4;++i){float f;assert(std::scanf("%f",&f)==1);v[i]=f;}}
int main(){
    SceneBase=0;SceneLayer=1;SceneShadowExtra=2;SceneShadow=3;
    auto m=SceneDesertCallback(make4(1,1,1,.5),make4(.2,.3,.4,.6),make4(.7,.8,.9,1),.8);
    auto z=SceneMaterialColour(m,0);assert(z.x==.7f&&z.y==.8f&&z.z==.9f&&z.w==.4f);
    int op;
    while(std::scanf("%d%d",&op,&mode)==2){
        float4 a,b,t0,t1,t2,t3,r;read4(a);read4(b);read4(t0);read4(t1);read4(t2);read4(t3);taps.clear();
        switch(op){
        case 0:r=SceneC1T0PS(a,t0,t1);break;
        case 1:r=SceneC2T0PS(a,b,t0,t1);break;
        case 2:r=SceneT1PS(a,t0,t1,t2);break;
        case 3:r=SceneT1StrictPS(a,t0,t1,t2);break;
        case 4:r=SceneInvertedPS(a,b,t0,t1,t2,t3);break;
        case 5:r=SceneTerrainPS(a,t0,t1,t2,t3);break;
        case 6:r=SceneCallbackPS(a,t0,t1,t2,t3);break;
        case 7:r=SceneDesertCallbackPS(a,t0,t1,t2,t3);break;
        case 8:r=SceneNPS(a,t0,t1);break;
        case 9:r=SceneT1NPS(a,t0,t1,t2);break;
        default:return 2;
        }
        for(int i=0;i<4;++i)std::printf(" %.9g",r[i]);
        std::printf(" | %zu",taps.size());
        for(auto t:taps)std::printf(" %d %d %.9g %.9g",t.slot,t.projected,t.x,t.y);
        std::puts("");
    }
}
