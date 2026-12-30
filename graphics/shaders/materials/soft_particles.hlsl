// Fixed-function-compatible, depth-aware unlit particles in legacy SDR space.
float4 WVP[4]:register(c0);
float4 UVX:register(c4); float4 UVY:register(c5);
float4 Policy:register(c6); // texture enabled, specular enabled, unused
struct Particle {float4 pos:POSITION;float4 colour:COLOR0;float3 spec:TEXCOORD2;float2 uv:TEXCOORD0;float depth:TEXCOORD1;};
Particle Vertex(float3 p,float4 c,float4 s,float2 uv){Particle o;float4 q=float4(p,1);o.pos=float4(dot(q,WVP[0]),dot(q,WVP[1]),dot(q,WVP[2]),dot(q,WVP[3]));o.depth=o.pos.w;o.colour=c;o.spec=s.rgb*Policy.y;float4 t=float4(uv,1,0);o.uv=float2(dot(t,UVX),dot(t,UVY));return o;}
Particle ColourVS(float3 p:POSITION,float4 c:COLOR0){return Vertex(p,c,0,0);}
Particle TextureVS(float3 p:POSITION,float4 c:COLOR0,float2 uv:TEXCOORD0){return Vertex(p,c,0,uv);}
Particle SpecVS(float3 p:POSITION,float4 c:COLOR0,float4 s:COLOR1){return Vertex(p,c,s,0);}
Particle SpecTextureVS(float3 p:POSITION,float4 c:COLOR0,float4 s:COLOR1,float2 uv:TEXCOORD0){return Vertex(p,c,s,uv);}
sampler2D Base:register(s0); sampler2D Geometry:register(s4);
float4 Grid:register(c0); // signed reciprocal dimensions encode texture/RGB fade; raw projection A,B (A=0 for geometry)
float4 SoftPS(float4 c:COLOR0,float3 spec:TEXCOORD2,float2 uv:TEXCOORD0,float depth:TEXCOORD1,float2 pos:VPOS):COLOR0 {
    float4 t=Grid.x<0?tex2D(Base,uv):float4(1,1,1,1);
    c=saturate(c*t);c.rgb=saturate(c.rgb+spec);
    float4 g=tex2D(Geometry,(floor(pos+.5)+.5)*abs(Grid.xy));
    float scene=Grid.z<0?(g.r<1&&g.r>=0?Grid.z/min(g.r-Grid.w,-1e-8):0):g.b;
    float l=saturate(dot(c.rgb,float3(.2126,.7152,.0722)));
    float radius=lerp(.6,2.4,sqrt(l));
    float fade=(scene>0&&depth>0)?smoothstep(0,radius,scene-depth):1;
    c.a*=fade;if(Grid.y<0)c.rgb*=fade;
    return c;
}
