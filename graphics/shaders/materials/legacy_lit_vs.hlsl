// Fixed-function FVF XYZ/XYZB3 + NORMAL + TEX1; non-indexed world matrices.
// Explicit row-major upload matches D3DMATRIX's row-vector convention.
row_major float4x4 WorldView[4] : register(c0);
row_major float3x3 NormalView[4] : register(c16);
row_major float4x4 Projection : register(c28);
float4 FogParams : register(c32); // start, end, density, vertex mode (0..3)
float4 VSFlags : register(c33); // normalize normals, range fog
struct VOut {float4 pos:POSITION0; float3 eye:TEXCOORD0; float3 normal:TEXCOORD1; float4 uv:TEXCOORD2; float3 fog:TEXCOORD3;};
float Fog(float z,float4 p) {
    if(p.w==1) return saturate(exp(-p.z*z));
    if(p.w==2) {float t=p.z*z;return saturate(exp(-t*t));}
    if(p.w==3) return saturate((p.y-z)/max(p.y-p.x,1e-6));
    return 1;
}
VOut finish(float4 p,float3 n,float4 uv) {
    VOut o; o.pos=mul(p,Projection);o.eye=p.xyz;
    o.normal=VSFlags.x!=0 ? n*rsqrt(max(dot(n,n),1e-20)) : n;
    o.uv=uv;o.fog=float3(o.pos.z,o.pos.w,Fog(VSFlags.y!=0?length(p.xyz):p.z,FogParams));return o;
}
VOut RigidVS(float3 p:POSITION0,float3 n:NORMAL0,float2 uv:TEXCOORD0) {
    return finish(mul(float4(p,1),WorldView[0]),mul(n,NormalView[0]),float4(uv,uv));
}
VOut weighted(float3 p,float3 weights,float3 n,float4 uv) {
    float4 w=float4(weights,1-weights.x-weights.y-weights.z);
    float4 pos=float4(p,1);
    float4 v=mul(pos,WorldView[0])*w.x+mul(pos,WorldView[1])*w.y+mul(pos,WorldView[2])*w.z+mul(pos,WorldView[3])*w.w;
    float3 normal=mul(n,NormalView[0])*w.x+mul(n,NormalView[1])*w.y+mul(n,NormalView[2])*w.z+mul(n,NormalView[3])*w.w;
    return finish(v,normal,uv);
}

VOut WeightedVS(float3 p:POSITION0,float3 w:BLENDWEIGHT0,float3 n:NORMAL0,float2 uv:TEXCOORD0) {return weighted(p,w,n,float4(uv,uv));}
VOut Rigid2VS(float3 p:POSITION0,float3 n:NORMAL0,float2 uv:TEXCOORD0,float2 uv1:TEXCOORD1) {return finish(mul(float4(p,1),WorldView[0]),mul(n,NormalView[0]),float4(uv,uv1));}
VOut Weighted2VS(float3 p:POSITION0,float3 w:BLENDWEIGHT0,float3 n:NORMAL0,float2 uv:TEXCOORD0,float2 uv1:TEXCOORD1) {return weighted(p,w,n,float4(uv,uv1));}
