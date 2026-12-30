// Candidate replacement for SceneN / SceneT1N. Original vertex constants.
// Compile SceneNVS / SceneT1NVS as vs_3_0; PS bindings in scene_ps.hlsl.
float4 Receiver[4] : register(c0);
float4 ShadowUV[4] : register(c4);
float4 WorldViewProjection[4] : register(c12);
float4 NormalTransform[3] : register(c16);
float4 UVOffset : register(c33);
float4 Transform(float4 p,float4 rows[4]) {
    return float4(dot(p,rows[0]),dot(p,rows[1]),dot(p,rows[2]),dot(p,rows[3]));
}
float3 Normal(float3 n) {
    float3 v=float3(dot(n,NormalTransform[0].xyz),dot(n,NormalTransform[1].xyz),dot(n,NormalTransform[2].xyz));
    return v*rsqrt(max(dot(v,v),1e-20));
}
struct NOut {float4 pos:POSITION0;float4 receiver:TEXCOORD0;float4 shadow:TEXCOORD1;float3 normal:TEXCOORD3;};
struct TOut {float4 pos:POSITION0;float2 uv:TEXCOORD0;float4 receiver:TEXCOORD1;float4 shadow:TEXCOORD2;float3 normal:TEXCOORD3;};
NOut SceneNVS(float4 p:POSITION0,float3 n:NORMAL0) {
    NOut o;o.pos=Transform(p,WorldViewProjection);o.receiver=Transform(p,Receiver);o.shadow=Transform(p,ShadowUV);o.normal=Normal(n);return o;
}
TOut SceneT1NVS(float4 p:POSITION0,float3 n:NORMAL0,float2 uv:TEXCOORD0) {
    TOut o;o.pos=Transform(p,WorldViewProjection);o.uv=uv+UVOffset.xy;o.receiver=Transform(p,Receiver);o.shadow=Transform(p,ShadowUV);o.normal=Normal(n);return o;
}
