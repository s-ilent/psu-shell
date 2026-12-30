// Capture-only world geometry. WVP rows are the original programmable
// constants c12..15, or a transposed fixed-function World*View*Projection.
float4 WVP[4] : register(c0);
float4 Project : register(c4); // inverse x/y projection scale, z/w sign, unused
float4 UVOffset : register(c5);
float4 TextureRowX : register(c6);
float4 TextureRowY : register(c7);
struct VOut {float4 pos:POSITION0;float3 eye:TEXCOORD0;float2 uv:TEXCOORD1;float4 colour:COLOR0;float2 uv1:TEXCOORD2;};
VOut world(float3 p,float4 colour,float2 uv) {
    VOut o;float4 q=float4(p,1);
    o.pos=float4(dot(q,WVP[0]),dot(q,WVP[1]),dot(q,WVP[2]),dot(q,WVP[3]));
    o.eye=float3(o.pos.x*Project.x,o.pos.y*Project.y,o.pos.w*Project.z);
    o.uv=uv+UVOffset.xy;o.uv1=uv;o.colour=colour;return o;
}
VOut ColourVS(float3 p:POSITION0,float4 colour:COLOR0) {return world(p,colour,0);}
VOut TextureVS(float3 p:POSITION0,float4 colour:COLOR0,float2 uv:TEXCOORD0) {return world(p,colour,uv);}
VOut TwoStageVS(float3 p:POSITION0,float4 colour:COLOR0,float2 uv:TEXCOORD0) {
    VOut o=world(p,colour,uv);
    // D3D9 fixed-function COUNT2 expands a float2 to (u,v,1,0).
    float4 q=float4(uv,1,0);
    o.uv=float2(dot(q,TextureRowX),dot(q,TextureRowY));return o;
}
sampler2D Base:register(s0);
sampler2D Layer:register(s1);
float4 Encode(float3 eye,float a) {
    float3 n=cross(ddx(eye),ddy(eye));n*=rsqrt(max(dot(n,n),1e-20));
    if(dot(n,eye)>0)n=-n;
    float2 oct=n.xy/max(abs(n.x)+abs(n.y)+abs(n.z),1e-20);
    if(n.z<0)oct=(1-abs(oct.yx))*float2(oct.x>=0?1:-1,oct.y>=0?1:-1);
    return float4(oct*.5+.5,abs(eye.z),saturate(a));
}
float4 EnvironmentOpaqueGeometryPS(float3 eye:TEXCOORD0):COLOR0{return Encode(eye,1);}
float4 ColourPS(float3 eye:TEXCOORD0,float4 colour:COLOR0):COLOR0 {return Encode(eye,colour.a); }
float4 TexturePS(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0):COLOR0 {return Encode(eye,colour.a*tex2D(Base,uv).a); }

float4 TwoStagePS(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0,float2 uv1:TEXCOORD2):COLOR0 {
    return Encode(eye,saturate(colour.a*tex2D(Base,uv).a+tex2D(Layer,uv1).a));
}
