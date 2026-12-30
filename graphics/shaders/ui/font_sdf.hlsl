// The native XYZRHW vertices, clipping, z and diffuse colours are unchanged.
// SDF atlas has exactly the original normalized UV layout.
sampler2D Field : register(s0);
float4 CellBounds : register(c0);
float4 FontSDF(float4 colour : COLOR0, float2 uv : TEXCOORD0) : COLOR0 {
    float d = tex2D(Field,clamp(uv,CellBounds.xy,CellBounds.zw)).a - 0.5;
    float width = max(length(float2(ddx(d),ddy(d))), 1.0/255.0);
    float coverage = saturate(0.5+d/width);
    float alpha = colour.a * coverage;
    clip(alpha - 1.0/255.0);
    return float4(colour.rgb,alpha);
}
