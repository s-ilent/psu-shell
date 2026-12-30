// Native scene colour reference. Separate material terms before shadowing.
// Explicit native sampler ABI; no runtime admission or extra pass implied.
sampler2D SceneBase : register(s0);
sampler2D SceneLayer : register(s1);
sampler2D SceneShadowExtra : register(s2);
sampler2D SceneShadow : register(s3);

struct SceneMaterial
{
    float4 diffuse;
    float3 additive;
};
SceneMaterial SceneDiffuse(float4 value)
{
    SceneMaterial m;
    m.diffuse = value;
    m.additive = (float3)0.0f;
    return m;
}
SceneMaterial SceneInverted(float4 colour, float secondaryAlpha, float4 base, float4 layer)
{
    float3 rgb = base.rgb * secondaryAlpha;
    rgb = (1.0f - layer.a) * rgb;
    return SceneDiffuse(float4(rgb * colour.rgb, colour.a));
}
SceneMaterial SceneTerrain(float4 colour, float4 base, float4 layer)
{
    return SceneDiffuse(float4(lerp(base.rgb, layer.rgb, layer.a), base.a) * colour);
}
SceneMaterial SceneCallback(float4 colour, float4 base, float mask)
{
    return SceneDiffuse(float4((base.rgb * colour.rgb) * mask, mask * colour.a));
}
SceneMaterial SceneDesertCallback(float4 colour, float4 base, float4 layer, float mask)
{
    SceneMaterial m = SceneDiffuse(float4(base.rgb * colour.rgb, mask * colour.a));
    m.additive = layer.rgb;
    return m;
}
// The visibility argument is the already selected material policy, NOT raw GTAO.
// Neutral colour uses exactly 1; later baked receiver policy may attenuate diffuse only.
float4 SceneMaterialColour(SceneMaterial m, float visibility)
{
    return float4(m.diffuse.rgb * visibility + m.additive, m.diffuse.a);
}
float ScenePenalty(float depth, float4 receiver, bool strict)
{
    float d = depth * receiver.w - receiver.z;
    float bounded = max(d, -1.60000002f);
    float penalty = (bounded * 6.66665971e-01f + 1.0f) * 7.99999982e-02f;
    return (strict ? d < 0.0f : d <= 0.0f) ? penalty : 0.0f;
}
float4 SceneShadowTaps(float4 uv)
{
    float4 d;
    d.x = tex2Dproj(SceneShadow, uv).r;
    d.y = tex2Dproj(SceneShadow, uv + float4(-1.00000001e-01f, -1.00000001e-01f, 0, 0)).r;
    d.z = tex2Dproj(SceneShadow, uv + float4(9.99999940e-02f, -1.00000001e-01f, 0, 0)).r;
    d.w = tex2Dproj(SceneShadow, uv + float4(-1.00000009e-01f, -3.00000012e-01f, 0, 0)).r;
    return d;
}
float SceneShadowMultiplier(float4 depths, float4 receiver, bool strict)
{
    float m = 1.0f - ScenePenalty(depths.x, receiver, strict);
    m -= ScenePenalty(depths.y, receiver, strict);
    m -= ScenePenalty(depths.z, receiver, strict);
    m -= ScenePenalty(depths.w, receiver, strict);
    return receiver.z - 8.50000024e-01f * receiver.w >= 0.0f ? m : 1.0f;
}
float4 SceneShade(SceneMaterial m, float4 depths, float4 receiver, bool strict, float visibility)
{
    float4 c = SceneMaterialColour(m, visibility);
    return float4(c.rgb * SceneShadowMultiplier(depths, receiver, strict), c.a);
}
// This input has already had its explicit ambient term selected by the caller.
// Native normal variants use subtractive shadows, without receiver fade.
float4 SceneSubtract(float4 colour, float4 depths, float4 receiver)
{
    float3 rgb = colour.rgb - ScenePenalty(depths.x, receiver, false);
    rgb -= ScenePenalty(depths.y, receiver, false);
    rgb -= ScenePenalty(depths.z, receiver, false);
    rgb -= ScenePenalty(depths.w, receiver, false);
    return float4(rgb, colour.a);
}
float4 SceneC1T0PS(float4 c : COLOR0, float4 r : TEXCOORD0, float4 s : TEXCOORD1) : COLOR0
{
    float4 depths = SceneShadowTaps(s);
    return SceneShade(SceneDiffuse(c), depths, r, false, 1.0f);
}
float4 SceneC2T0PS(float4 c : COLOR0, float4 d : COLOR1, float4 r : TEXCOORD0, float4 s : TEXCOORD1) : COLOR0
{
    float4 depths = SceneShadowTaps(s);
    return SceneShade(SceneDiffuse(c * d), depths, r, false, 1.0f);
}
float4 SceneT1Common(float4 c, float4 uv, float4 r, float4 s, bool strict)
{
    float4 depths = SceneShadowTaps(s);
    float4 base = tex2D(SceneBase, uv.xy);
    return SceneShade(SceneDiffuse(base * c), depths, r, strict, 1.0f);
}
float4 SceneT1PS(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2) : COLOR0
{
    return SceneT1Common(c, uv, r, s, false);
}
float4 SceneT1StrictPS(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2) : COLOR0
{
    return SceneT1Common(c, uv, r, s, true);
}
float4 SceneInvertedPS(float4 c : COLOR0, float4 d : COLOR1, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1,
                       float4 r : TEXCOORD2, float4 s : TEXCOORD3) : COLOR0
{
    float4 depths = SceneShadowTaps(s);
    float4 layer = tex2D(SceneLayer, uv1.xy);
    float4 base = tex2D(SceneBase, uv0.xy);
    return SceneShade(SceneInverted(c, d.a, base, layer), depths, r, false, 1.0f);
}
float4 SceneTerrainPS(float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1,
                      float4 r : TEXCOORD2, float4 s : TEXCOORD3) : COLOR0
{
    float4 depths = SceneShadowTaps(s);
    float4 layer = tex2D(SceneLayer, uv1.xy);
    float4 base = tex2D(SceneBase, uv0.xy);
    return SceneShade(SceneTerrain(c, base, layer), depths, r, false, 1.0f);
}
float4 SceneCallbackPS(float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1,
                       float4 r : TEXCOORD2, float4 s : TEXCOORD3) : COLOR0
{
    float4 depths = SceneShadowTaps(s);
    float4 base = tex2D(SceneBase, uv0.xy);
    float mask = tex2D(SceneBase, uv1.xy).a;
    return SceneShade(SceneCallback(c, base, mask), depths, r, false, 1.0f);
}
float4 SceneDesertCallbackPS(float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1,
                             float4 r : TEXCOORD2, float4 s : TEXCOORD3) : COLOR0
{
    float4 depths = SceneShadowTaps(s);
    float4 base = tex2D(SceneBase, uv0.xy);
    float4 layer = tex2D(SceneLayer, uv1.xy);
    float mask = tex2D(SceneBase, uv1.xy).a;
    return SceneShade(SceneDesertCallback(c, base, layer, mask), depths, r, false, 1.0f);
}
float4 SceneNPS(float4 c : COLOR0, float4 r : TEXCOORD0, float4 s : TEXCOORD1) : COLOR0
{
    float4 depths;
    depths.x = tex2Dproj(SceneShadow, s).r;
    depths.y = tex2Dproj(SceneShadowExtra, s + float4(-1.00000001e-01f, -1.00000001e-01f, 0, 0)).r;
    depths.z = tex2Dproj(SceneShadowExtra, s + float4(9.99999940e-02f, -1.00000001e-01f, 0, 0)).r;
    depths.w = tex2Dproj(SceneShadowExtra, s + float4(-1.00000009e-01f, -3.00000012e-01f, 0, 0)).r;
    return SceneSubtract(c, depths, r);
}
float4 SceneT1NPS(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2) : COLOR0
{
    float4 depths;
    // The native sample schedule and penalty subtraction order differ from SceneN.
    depths.y = tex2Dproj(SceneShadow, s + float4(-1.00000001e-01f, -1.00000001e-01f, 0, 0)).r;
    depths.x = tex2Dproj(SceneShadow, s).r;
    float4 base = tex2D(SceneBase, uv.xy);
    depths.z = tex2Dproj(SceneShadow, s + float4(9.99999940e-02f, -1.00000001e-01f, 0, 0)).r;
    depths.w = tex2Dproj(SceneShadow, s + float4(-1.00000009e-01f, -3.00000012e-01f, 0, 0)).r;
    return SceneSubtract(base * c, depths, r);
}

#if defined(PSU_NATIVE_TABLE_FOG)
// Reuse the fixed-material table-fog state contract; preserve material alpha.
float4 SceneFogParams : register(c75);
float4 SceneFogColour : register(c76);
float4 SceneFogProjection : register(c77);
float4 SceneTableFog(float4 colour, float2 fogClip)
{
    float z = SceneFogProjection.w > 0.0f ? abs(fogClip.y) : fogClip.x / fogClip.y;
    float d = SceneFogParams.z * z;
    float f = SceneFogParams.w == 3.0f ? saturate((SceneFogParams.y - z) / (SceneFogParams.y - SceneFogParams.x)) :
              SceneFogParams.w == 1.0f ? saturate(exp(-d)) : saturate(exp(-d * d));
    return float4(lerp(SceneFogColour.rgb, colour.rgb, f), colour.a);
}
float4 SceneC1T0PSFog(float4 c : COLOR0, float4 r : TEXCOORD0, float4 s : TEXCOORD1, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneC1T0PS(c, r, s), fogClip);
}
float4 SceneC2T0PSFog(float4 c : COLOR0, float4 d : COLOR1, float4 r : TEXCOORD0, float4 s : TEXCOORD1, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneC2T0PS(c, d, r, s), fogClip);
}
float4 SceneCallbackPSFog(float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneCallbackPS(c, uv0, uv1, r, s), fogClip);
}
float4 SceneDesertCallbackPSFog(float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneDesertCallbackPS(c, uv0, uv1, r, s), fogClip);
}
float4 SceneInvertedPSFog(float4 c : COLOR0, float4 d : COLOR1, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneInvertedPS(c, d, uv0, uv1, r, s), fogClip);
}
float4 SceneNPSFog(float4 c : COLOR0, float4 r : TEXCOORD0, float4 s : TEXCOORD1, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneNPS(c, r, s), fogClip);
}
float4 SceneT1NPSFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneT1NPS(c, uv, r, s), fogClip);
}
float4 SceneT1PSFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneT1PS(c, uv, r, s), fogClip);
}
float4 SceneT1StrictPSFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneT1StrictPS(c, uv, r, s), fogClip);
}
float4 SceneTerrainPSFog(float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float2 fogClip : TEXCOORD6) : COLOR0
{
    return SceneTableFog(SceneTerrainPS(c, uv0, uv1, r, s), fogClip);
}
#endif

#if defined(PSU_NATIVE_PIXEL_LIGHT)
// Pack the six consumed native VS rows into one contiguous PS upload.
float4 PixelLight0 : register(c80);
float4 PixelConstant : register(c81);
float4 PixelDirection0 : register(c82);
float4 PixelLight1 : register(c83);
float4 PixelAmbient : register(c84);
float4 PixelDirection1 : register(c85);
float4 ScenePixelLight(float3 n,float alpha,float visibility)
{
    n *= rsqrt(max(dot(n,n),1e-20f));
    float3 direct=PixelLight0.rgb*max(dot(n,-PixelDirection0.xyz),0)
                 +PixelLight1.rgb*max(dot(n,-PixelDirection1.xyz),0)
                 +PixelConstant.rgb;
    // Match the old ambient split at vis=0 and 1, preserving native saturation.
    return float4(lerp(saturate(direct),saturate(direct+PixelAmbient.rgb),visibility),alpha);
}
float4 SceneNPSPixel(float4 c:COLOR0,float4 r:TEXCOORD0,float4 s:TEXCOORD1,float3 n:TEXCOORD5
#ifdef PSU_NATIVE_TABLE_FOG
    ,float2 fog:TEXCOORD6
#endif
):COLOR0
{
    float4 result=SceneNPS(ScenePixelLight(n,c.a,1),r,s);
#ifdef PSU_NATIVE_TABLE_FOG
    result=SceneTableFog(result,fog);
#endif
    return result;
}
float4 SceneT1NPSPixel(float4 c:COLOR0,float4 uv:TEXCOORD0,float4 r:TEXCOORD1,float4 s:TEXCOORD2,float3 n:TEXCOORD5
#ifdef PSU_NATIVE_TABLE_FOG
    ,float2 fog:TEXCOORD6
#endif
):COLOR0
{
    float4 result=SceneT1NPS(ScenePixelLight(n,c.a,1),uv,r,s);
#ifdef PSU_NATIVE_TABLE_FOG
    result=SceneTableFog(result,fog);
#endif
    return result;
}
#endif
