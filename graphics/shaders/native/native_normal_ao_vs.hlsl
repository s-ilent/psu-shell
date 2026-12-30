// Native geometry/AO wrappers over the neutral scene vertex implementation.
#include "native_scene_vertex.hlsl"
float4 Project:register(c190);
float3 Eye(float4 clip){return float3(clip.x*Project.x,clip.y*Project.y,clip.w*Project.z);}
struct NOut{float4 pos:POSITION0;float4 colour:COLOR0;float4 receiver:TEXCOORD0;float4 shadow:TEXCOORD1;float3 eye:TEXCOORD4;float3 noAmbient:TEXCOORD5;};
struct TOut{float4 pos:POSITION0;float4 colour:COLOR0;float4 uv:TEXCOORD0;float4 receiver:TEXCOORD1;float4 shadow:TEXCOORD2;float3 eye:TEXCOORD4;float3 noAmbient:TEXCOORD5;};
float4 NativeLight(float3 n,out float3 noAmbient){
    float4 normal=float4(n,0);
    // Retain the existing AO path's small-normal guard and pre-interpolation clamp.
    noAmbient=saturate(SceneVertexLight(normal,0,1e-20f).rgb);
    return saturate(SceneVertexLight(normal,SceneAmbient.rgb,1e-20f));
}
NOut NativeNVS(float4 p:POSITION0,float3 n:NORMAL0){NOut o;float4 c=NativeLight(n,o.noAmbient);SceneOut0 a=SceneMake0(p,c);o.pos=a.pos;o.colour=a.colour;o.receiver=a.t0;o.shadow=a.t1;o.eye=Eye(a.pos);return o;}
TOut NativeT1NVS(float4 p:POSITION0,float3 n:NORMAL0,float2 uv:TEXCOORD0){TOut o;float4 c=NativeLight(n,o.noAmbient);SceneOut1 a=SceneMake1(p,c,SceneScroll0(float4(uv,0,0)));o.pos=a.pos;o.colour=a.colour;o.uv=a.t0;o.receiver=a.t1;o.shadow=a.t2;o.eye=Eye(a.pos);return o;}

// Preserve the existing augmented output ABI, including unused zero lanes.
struct BakedOut {
    float4 pos:POSITION0;float4 colour:COLOR0;float4 secondary:COLOR1;
    float4 t0:TEXCOORD0;float4 t1:TEXCOORD1;float4 t2:TEXCOORD2;float4 t3:TEXCOORD3;
    float3 eye:TEXCOORD4;
};
BakedOut BakedFrom0(SceneOut0 a,float4 secondary){
    BakedOut o;o.pos=a.pos;o.colour=a.colour;o.secondary=secondary;
    o.t0=a.t0;o.t1=a.t1;o.t2=0;o.t3=0;o.eye=Eye(a.pos);return o;
}
BakedOut BakedFrom1(SceneOut1 a){
    BakedOut o;o.pos=a.pos;o.colour=a.colour;o.secondary=0;
    o.t0=a.t0;o.t1=a.t1;o.t2=a.t2;o.t3=0;o.eye=Eye(a.pos);return o;
}
BakedOut BakedFrom2(SceneOut2C2 a){
    BakedOut o;o.pos=a.pos;o.colour=a.colour;o.secondary=a.secondary;
    o.t0=a.t0;o.t1=a.t1;o.t2=a.t2;o.t3=a.t3;o.eye=Eye(a.pos);return o;
}
BakedOut BakedC1T0VS(float4 p:POSITION0,float4 c:COLOR0){return BakedFrom0(SceneC1T0VS(p,c),0);}
BakedOut BakedC2T0VS(float4 p:POSITION0,float4 c:COLOR0,float4 d:COLOR1){return BakedFrom0(SceneC1T0VS(p,c),saturate(d));}
BakedOut BakedC1T1VS(float4 p:POSITION0,float4 c:COLOR0,float2 uv:TEXCOORD0){return BakedFrom1(SceneC1T1VS(p,c,float4(uv,0,0)));}
BakedOut BakedT1VS(float4 p:POSITION0,float2 uv:TEXCOORD0){return BakedFrom1(SceneT1VS(p,float4(uv,0,0)));}
BakedOut BakedScaledT2VS(float4 p:POSITION0,float4 c:COLOR0,float2 uv:TEXCOORD0,float2 uv1:TEXCOORD1){return BakedFrom2(SceneC1T2VS(p,c,float4(uv,0,0),float4(uv1,0,0)));}
BakedOut BakedC1T2VS(float4 p:POSITION0,float4 c:COLOR0,float2 uv:TEXCOORD0,float2 uv1:TEXCOORD1){return BakedFrom2(SceneDesertVS(p,c,float4(uv,0,0),float4(uv1,0,0)));}
BakedOut BakedC2T2VS(float4 p:POSITION0,float4 c:COLOR0,float4 d:COLOR1,float2 uv:TEXCOORD0,float2 uv1:TEXCOORD1){return BakedFrom2(SceneC2T2VS(p,c,d,float4(uv,0,0),float4(uv1,0,0)));}

#if defined(PSU_NATIVE_PIXEL_LIGHT)
// The lighting normal is in native light space. AO needs view space:
// reconstruct the linear model-view rows from Eye(clip) and use their
// inverse transpose, up to a positive scale. Do not assume c16 is view space.
float3 NativeEyeNormal(float3 n)
{
    float3 x=SceneClipRows[0].xyz*Project.x;
    float3 y=SceneClipRows[1].xyz*Project.y;
    float3 z=SceneClipRows[3].xyz*Project.z;
    float3 a=cross(y,z), b=cross(z,x), c=cross(x,y);
    float det=dot(x,a);
    float scale=max(max(dot(a,a),dot(b,b)),dot(c,c));
    if (!(scale>1e-30) || !(abs(det)>1e-12*sqrt(scale)*length(x))) return 0;
    return float3(dot(a,n),dot(b,n),dot(c,n))*(det<0?-1:1)*rsqrt(scale);
}
struct NPixelOut {
    float4 pos:POSITION0;float4 colour:COLOR0;
    float4 receiver:TEXCOORD0;float4 shadow:TEXCOORD1;
    float3 eye:TEXCOORD4;float3 lightNormal:TEXCOORD5;float3 eyeNormal:TEXCOORD7;
};
struct TPixelOut {
    float4 pos:POSITION0;float4 colour:COLOR0;
    float4 uv:TEXCOORD0;float4 receiver:TEXCOORD1;float4 shadow:TEXCOORD2;
    float3 eye:TEXCOORD4;float3 lightNormal:TEXCOORD5;float3 eyeNormal:TEXCOORD7;
};
NPixelOut NativeNVSPixel(float4 p:POSITION0,float3 n:NORMAL0)
{
    ScenePixelNOut a=SceneNVSPixel(p,float4(n,0));
    NPixelOut o; o.pos=a.pos;o.colour=a.colour;o.receiver=a.r;o.shadow=a.s;
    o.eye=Eye(a.pos);o.lightNormal=a.n;o.eyeNormal=NativeEyeNormal(n);return o;
}
TPixelOut NativeT1NVSPixel(float4 p:POSITION0,float3 n:NORMAL0,float2 uv:TEXCOORD0)
{
    ScenePixelT1NOut a=SceneT1NVSPixel(p,float4(n,0),float4(uv,0,0));
    TPixelOut o; o.pos=a.pos;o.colour=a.colour;o.uv=a.uv;o.receiver=a.r;o.shadow=a.s;
    o.eye=Eye(a.pos);o.lightNormal=a.n;o.eyeNormal=NativeEyeNormal(n);return o;
}
#endif
