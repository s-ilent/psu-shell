// Host-only HLSL subset shim. The included source is mechanically stripped
// of D3D semantic/register annotations by test_native_passes.py.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <vector>
using float2 = float __attribute__((ext_vector_type(2)));
using float4 = float __attribute__((ext_vector_type(4)));
using sampler2D = int;
struct Tap { int slot; float x, y; };
static std::vector<Tap> taps;
static float4 max(float4 a, float4 b) {
    float4 r; for(int i=0;i<4;++i) r[i]=std::max(a[i],b[i]); return r;
}
static float4 saturate(float4 a) {
    float4 r; for(int i=0;i<4;++i) r[i]=std::min(1.f,std::max(0.f,a[i])); return r;
}
// Asymmetric, signed, nonconstant texture oracle; all channels matter.
// No real sampler/filter hardware is emulated.
static float4 tex2D(sampler2D s, float2 uv) {
    taps.push_back({s,uv.x,uv.y});
    float4 r;
    for (int k=0;k<4;++k)
        r[k]=uv.x*(float)(k+1)+uv.y*(float)(3-k)+(float)s*0.375f-(float)k*0.25f;
    return r;
}
#include "native_passes_host.inc"
static void read4(float4& v) {
    for(int i=0;i<4;++i){float f;assert(std::scanf("%f",&f)==1);v[i]=f;}
}
static void print4(float4 v) {for(int i=0;i<4;++i) std::printf(" %.9g",v[i]);}
int main(){
    NativeSource0=0; NativeSource1=1;
    int op;
    while(std::scanf("%d",&op)==1){
        float4 a,b,c;read4(a);read4(b);read4(c);
        for(auto& x:NativeGlareOffset)read4(x);
        taps.clear();
        if(op==0)print4(NativeWhitePS());
        else if(op==1)print4(NativeDepthPS(a));
        else if(op==2)print4(NativeVelocityPS(a));
        else if(op==3)print4(NativeGlareFirstPS(a.xy));
        else if(op==4)print4(NativeGlareSecondPS(a.xy));
        else if(op==5)print4(NativeVelocityMapPS(a.xy));
        else if(op==6){auto r=NativeScreenXYVS(a,b,c);print4(r.position);print4(r.colour);std::printf(" %.9g %.9g",r.uv.x,r.uv.y);}
        else if(op==7){auto r=NativeScreenXYZWVS(a,b,c);print4(r.position);print4(r.colour);print4(r.uv);}
        else return 2;
        std::printf(" | %zu",taps.size());
        for(auto t:taps)std::printf(" %d %.9g %.9g",t.slot,t.x,t.y);
        std::puts("");
    }
}
