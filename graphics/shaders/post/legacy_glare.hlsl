// Separate builds (/D FIRST_STAGE=1 for the first pass).
// Preserve the original alpha behavior; the pyramid's RGB-only intermediates
// are NOT drop-in replacements for either original shader.
#if FIRST_STAGE
sampler2D Source:register(s0);
float4 Offset[8]:register(c0);
float4 LegacyFirst(float2 uv:TEXCOORD0):COLOR0 {
    float4 peak=0;
    [unroll] for(int i=0;i<8;i++)peak=max(peak,tex2D(Source,uv-Offset[i].xy));
    return peak;
}
// Controlled experiment using exactly the old sample coordinates.
// Preserve alpha maximum independently of RGB to avoid changing mask semantics.
float4 WeightedFirst(float2 uv:TEXCOORD0):COLOR0 {
    float4 peak=0,avg=0;
    [unroll] for(int i=0;i<8;i++){float4 c=tex2D(Source,uv-Offset[i].xy);peak=max(peak,c);avg+=c;}
    return float4(lerp(avg.rgb/8,peak.rgb,.5),peak.a);
}
#else
sampler2D VectorMap:register(s0);
sampler2D Source:register(s1);
float4 LegacySecond(float2 uv:TEXCOORD0):COLOR0 {
    float2 delta=tex2D(VectorMap,uv).xy-.5;
    return (tex2D(Source,uv)+tex2D(Source,uv+delta/3)+tex2D(Source,uv+delta*2/3)+tex2D(Source,uv+delta))*.25;
}
#endif
