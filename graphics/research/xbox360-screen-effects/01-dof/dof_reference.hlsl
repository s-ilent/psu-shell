// Portable mathematical reference, not compiled or validated on hardware.
// SceneDepth must represent the original resolved depth.r domain, not linear Z.
Texture2D SceneColour : register(t0);
Texture2D SceneDepth : register(t1);
Texture2D BlurredColour : register(t2);
SamplerState ColourSampler : register(s0);
SamplerState DepthSampler : register(s1);
cbuffer Parameters : register(b0) {
    float2 InvFullResolution;
    float DepthThreshold;
    float AlphaCap;
};
// Render to floor(full resolution / 2), without blending.
float4 BlurHalfRes(float2 uv : TEXCOORD0) : SV_Target {
    float2 delta = 2 * InvFullResolution;
    float4 accum = 0;
    [unroll] for (int y=-1; y<=1; ++y) {
        [unroll] for (int x=-1; x<=1; ++x) {
            float w = (2-abs(x))*(2-abs(y));
            accum += w * SceneColour.Sample(ColourSampler, uv+float2(x,y)*delta);
        }
    }
    return accum / 16;
}
// Draw to original scene with SRC_ALPHA / INV_SRC_ALPHA.
// Intentional correction: clamp lower bound before cubing. The native source
// overwrites its max(0,alpha) with min(cap,alpha), permitting negative alpha.
float4 Composite(float2 uv : TEXCOORD0) : SV_Target {
    float a = (SceneDepth.Sample(DepthSampler,uv).r - DepthThreshold) / (1-DepthThreshold);
    a = clamp(a, 0, AlphaCap);
    return float4(BlurredColour.Sample(ColourSampler,uv).rgb, a*a*a);
}