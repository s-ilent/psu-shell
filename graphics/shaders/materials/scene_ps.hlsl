// Candidate per-pixel lighting. Host must copy original VS c39,41,43,46,48,50
// into PS c16..21 on every affected draw, not overwrite original shared state.
// Keep original shadow sampler asymmetry (SceneN uses s2 for offset taps).
float4 Light1 : register(c16);
float4 ConstantLight : register(c17);
float4 Direction1 : register(c18);
float4 Light2 : register(c19);
float4 Ambient : register(c20);
float4 Direction2 : register(c21);
sampler2D Diffuse : register(s0);
sampler2D OffsetShadow : register(s2);
sampler2D Shadow : register(s3);
float4 EvaluateLight(float3 n) {
    n*=rsqrt(max(dot(n,n),1e-20));
    float4 c=Light1*max(dot(n,-Direction1.xyz),0)+Light2*max(dot(n,-Direction2.xyz),0);
    c.rgb+=ConstantLight.rgb+Ambient.rgb;
    // Original vs_1_1 COLOR interpolator is bounded; approximate that contract.
    return saturate(c);
}
float Penalty(float sampled,float4 receiver) {
    float d=sampled*receiver.w-receiver.z;
    return d<=0 ? (max(d,-1.6)*0.666665971+1)*0.08 : 0;
}
float3 OffsetPenalties(sampler2D s,float4 uv,float4 receiver) {
    return float3(Penalty(tex2Dproj(s,uv+float4(-.1,-.1,0,0)).r,receiver),
                  Penalty(tex2Dproj(s,uv+float4( .1,-.1,0,0)).r,receiver),
                  Penalty(tex2Dproj(s,uv+float4(-.1,-.3,0,0)).r,receiver));
}
float4 SceneNPS(float4 receiver:TEXCOORD0,float4 shadow:TEXCOORD1,float3 n:TEXCOORD3):COLOR0 {
    float4 c=EvaluateLight(n);float3 penalties=OffsetPenalties(OffsetShadow,shadow,receiver);
    c.rgb-=Penalty(tex2Dproj(Shadow,shadow).r,receiver)+dot(penalties,float3(1,1,1));return c;
}
float4 SceneT1NPS(float2 uv:TEXCOORD0,float4 receiver:TEXCOORD1,float4 shadow:TEXCOORD2,float3 n:TEXCOORD3):COLOR0 {
    float4 c=EvaluateLight(n)*tex2D(Diffuse,uv);float3 penalties=OffsetPenalties(Shadow,shadow,receiver);
    c.rgb-=Penalty(tex2Dproj(Shadow,shadow).r,receiver)+dot(penalties,float3(1,1,1));return c;
}
