// Shared native scene VS. Preserve per-entry input/output semantics and c-register ABI.
float4 SceneReceiverRows[4] : register(c0);
float4 SceneShadowRows[4] : register(c4);
float4 SceneClipRows[4] : register(c12);
float4 SceneNormalRows[3] : register(c16);
float4 SceneMaterialColour : register(c28);
float4 SceneSecondary : register(c29);
float4 SceneUVOffset : register(c33);
float4 SceneLight0 : register(c39);
float4 SceneConstantLight : register(c41);
float4 SceneDirection0 : register(c43);
float4 SceneLight1 : register(c46);
float4 SceneAmbient : register(c48);
float4 SceneDirection1 : register(c50);
float4 SceneNormalProjection0 : register(c152);
float4 SceneNormalProjection1 : register(c153);

float4 SceneRows(float4 p, float4 rows[4])
{
    return float4(dot(p, rows[0]), dot(p, rows[1]), dot(p, rows[2]), dot(p, rows[3]));
}
struct SceneTransforms
{
    float4 clip, receiver, shadow;
};
SceneTransforms SceneTransform(float4 p)
{
    SceneTransforms t;
    t.clip = SceneRows(p, SceneClipRows);
    t.receiver = SceneRows(p, SceneReceiverRows);
    t.shadow = SceneRows(p, SceneShadowRows);
    return t;
}
float4 SceneScroll0(float4 uv)
{
    return float4(uv.xy + SceneUVOffset.xy, 0, 0);
}
float4 SceneScroll1(float4 uv)
{
    return float4(uv.xy + SceneUVOffset.zw, 0, 0);
}
// Separate ambient input for future geometry/forward variants. The neutral
// entry points pass the archived c48 RGB and retain the original alpha equation.
float4 SceneVertexLight(float4 normal, float3 ambient, float minLengthSquared)
{
    float3 n = float3(dot(normal.xyz, SceneNormalRows[0].xyz),
                      dot(normal.xyz, SceneNormalRows[1].xyz),
                      dot(normal.xyz, SceneNormalRows[2].xyz));
    float lengthSquared = dot(n, n);
    n *= rsqrt(minLengthSquared > 0.0f ? max(lengthSquared, minLengthSquared) : lengthSquared);
    float d0 = max(dot(n, -SceneDirection0.xyz), 0.0f);
    float d1 = max(dot(n, -SceneDirection1.xyz), 0.0f);
    float4 c = SceneLight0 * d0;
    c.rgb += SceneConstantLight.rgb;
    c.rgb += ambient;
    return SceneLight1 * d1 + c;
}
struct SceneOut0
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
};
struct SceneOut0C2
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 secondary : COLOR1;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
};
struct SceneOut1
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float4 t2 : TEXCOORD2;
};
struct SceneOut2
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float4 t2 : TEXCOORD2;
    float4 t3 : TEXCOORD3;
};
struct SceneOut2C2
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 secondary : COLOR1;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float4 t2 : TEXCOORD2;
    float4 t3 : TEXCOORD3;
};
SceneOut0 SceneMake0(float4 p, float4 c)
{
    SceneTransforms t = SceneTransform(p);
    SceneOut0 o;
    o.pos = t.clip;
    o.colour = saturate(c);
    o.t0 = t.receiver;
    o.t1 = t.shadow;
    return o;
}
SceneOut1 SceneMake1(float4 p, float4 c, float4 uv)
{
    SceneOut0 a = SceneMake0(p, c);
    SceneOut1 o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.t0 = uv;
    o.t1 = a.t0;
    o.t2 = a.t1;
    return o;
}
SceneOut2 SceneMake2(float4 p, float4 c, float4 uv0, float4 uv1)
{
    SceneOut0 a = SceneMake0(p, c);
    SceneOut2 o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.t0 = uv0;
    o.t1 = uv1;
    o.t2 = a.t0;
    o.t3 = a.t1;
    return o;
}
SceneOut2C2 SceneAddSecondary(SceneOut2 a, float4 d)
{
    SceneOut2C2 o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.secondary = saturate(d);
    o.t0 = a.t0;
    o.t1 = a.t1;
    o.t2 = a.t2;
    o.t3 = a.t3;
    return o;
}
SceneOut0 SceneC1T0VS(float4 p : POSITION0, float4 c : COLOR0)
{
    return SceneMake0(p, c);
}
SceneOut0C2 SceneC2T0VS(float4 p : POSITION0, float4 c : COLOR0, float4 d : COLOR1)
{
    SceneOut0 a = SceneMake0(p, c);
    SceneOut0C2 o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.secondary = saturate(d);
    o.t0 = a.t0;
    o.t1 = a.t1;
    return o;
}
SceneOut1 SceneC1T1VS(float4 p : POSITION0, float4 c : COLOR0, float4 uv : TEXCOORD0)
{
    return SceneMake1(p, c, SceneScroll0(uv));
}
SceneOut2C2 SceneC1T2VS(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneAddSecondary(SceneMake2(p, c * SceneMaterialColour, SceneScroll0(uv0), SceneScroll1(uv1)), SceneSecondary);
}
SceneOut2C2 SceneDesertVS(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneAddSecondary(SceneMake2(p, c, SceneScroll0(uv0), SceneScroll1(uv1)), SceneSecondary);
}
SceneOut2C2 SceneC2T2VS(float4 p : POSITION0, float4 c : COLOR0, float4 d : COLOR1, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneAddSecondary(SceneMake2(p, c, SceneScroll0(uv0), SceneScroll1(uv1)), d);
}
SceneOut0 SceneNVS(float4 p : POSITION0, float4 n : NORMAL0)
{
    return SceneMake0(p, SceneVertexLight(n, SceneAmbient.rgb, 0.0f));
}
SceneOut1 SceneT1NVS(float4 p : POSITION0, float4 n : NORMAL0, float4 uv : TEXCOORD0)
{
    return SceneMake1(p, SceneVertexLight(n, SceneAmbient.rgb, 0.0f), SceneScroll0(uv));
}
SceneOut1 SceneNrmVS(float4 p : POSITION0, float4 n : NORMAL0)
{
    // The archive projects (normal.x, normal.y, 1), not normal.xyz.
    float3 planar = float3(n.xy, 1.0f);
    float4 uv = float4(dot(planar, SceneNormalProjection0.xyz), dot(planar, SceneNormalProjection1.xyz), 0, 0);
    return SceneMake1(p, (float4)1.0f, uv);
}
SceneOut1 SceneT1VS(float4 p : POSITION0, float4 uv : TEXCOORD0)
{
    return SceneMake1(p, SceneSecondary, SceneScroll0(uv));
}
SceneOut1 SceneTex1VS(float4 p : POSITION0, float4 c : COLOR0, float4 uv : TEXCOORD0)
{
    return SceneMake1(p, c, uv);
}
SceneOut2 SceneTex2VS(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneMake2(p, c, uv0, uv1);
}
SceneOut2 SceneDesertCallbackVS(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneMake2(p, c, SceneScroll0(uv0), SceneScroll1(uv1));
}

#if defined(PSU_NATIVE_TABLE_FOG)
// Perspective-correct clip Z/W; their ratio is screen depth.
struct SceneOut0Fog
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float2 fogClip : TEXCOORD6;
};
SceneOut0Fog SceneOut0WithFog(SceneOut0 a)
{
    SceneOut0Fog o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.t0 = a.t0;
    o.t1 = a.t1;
    o.fogClip = a.pos.zw;
    return o;
}
struct SceneOut0C2Fog
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 secondary : COLOR1;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float2 fogClip : TEXCOORD6;
};
SceneOut0C2Fog SceneOut0C2WithFog(SceneOut0C2 a)
{
    SceneOut0C2Fog o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.secondary = a.secondary;
    o.t0 = a.t0;
    o.t1 = a.t1;
    o.fogClip = a.pos.zw;
    return o;
}
struct SceneOut1Fog
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float4 t2 : TEXCOORD2;
    float2 fogClip : TEXCOORD6;
};
SceneOut1Fog SceneOut1WithFog(SceneOut1 a)
{
    SceneOut1Fog o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.t0 = a.t0;
    o.t1 = a.t1;
    o.t2 = a.t2;
    o.fogClip = a.pos.zw;
    return o;
}
struct SceneOut2Fog
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float4 t2 : TEXCOORD2;
    float4 t3 : TEXCOORD3;
    float2 fogClip : TEXCOORD6;
};
SceneOut2Fog SceneOut2WithFog(SceneOut2 a)
{
    SceneOut2Fog o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.t0 = a.t0;
    o.t1 = a.t1;
    o.t2 = a.t2;
    o.t3 = a.t3;
    o.fogClip = a.pos.zw;
    return o;
}
struct SceneOut2C2Fog
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 secondary : COLOR1;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
    float4 t2 : TEXCOORD2;
    float4 t3 : TEXCOORD3;
    float2 fogClip : TEXCOORD6;
};
SceneOut2C2Fog SceneOut2C2WithFog(SceneOut2C2 a)
{
    SceneOut2C2Fog o;
    o.pos = a.pos;
    o.colour = a.colour;
    o.secondary = a.secondary;
    o.t0 = a.t0;
    o.t1 = a.t1;
    o.t2 = a.t2;
    o.t3 = a.t3;
    o.fogClip = a.pos.zw;
    return o;
}
SceneOut0Fog SceneC1T0VSFog(float4 p : POSITION0, float4 c : COLOR0)
{
    return SceneOut0WithFog(SceneC1T0VS(p, c));
}
SceneOut1Fog SceneC1T1VSFog(float4 p : POSITION0, float4 c : COLOR0, float4 uv : TEXCOORD0)
{
    return SceneOut1WithFog(SceneC1T1VS(p, c, uv));
}
SceneOut2C2Fog SceneC1T2VSFog(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneOut2C2WithFog(SceneC1T2VS(p, c, uv0, uv1));
}
SceneOut0C2Fog SceneC2T0VSFog(float4 p : POSITION0, float4 c : COLOR0, float4 d : COLOR1)
{
    return SceneOut0C2WithFog(SceneC2T0VS(p, c, d));
}
SceneOut2C2Fog SceneC2T2VSFog(float4 p : POSITION0, float4 c : COLOR0, float4 d : COLOR1, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneOut2C2WithFog(SceneC2T2VS(p, c, d, uv0, uv1));
}
SceneOut2Fog SceneDesertCallbackVSFog(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneOut2WithFog(SceneDesertCallbackVS(p, c, uv0, uv1));
}
SceneOut2C2Fog SceneDesertVSFog(float4 p : POSITION0, float4 c : COLOR0, float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1)
{
    return SceneOut2C2WithFog(SceneDesertVS(p, c, uv0, uv1));
}
SceneOut0Fog SceneNVSFog(float4 p : POSITION0, float4 n : NORMAL0)
{
    return SceneOut0WithFog(SceneNVS(p, n));
}
SceneOut1Fog SceneT1NVSFog(float4 p : POSITION0, float4 n : NORMAL0, float4 uv : TEXCOORD0)
{
    return SceneOut1WithFog(SceneT1NVS(p, n, uv));
}
SceneOut1Fog SceneT1VSFog(float4 p : POSITION0, float4 uv : TEXCOORD0)
{
    return SceneOut1WithFog(SceneT1VS(p, uv));
}
#endif

#if defined(PSU_NATIVE_PIXEL_LIGHT)
// Preserve native vertex alpha, interpolate the transformed normal in float
// varyings (not COLOR, which clamps), and normalize only in the pixel shader.
float3 ScenePixelNormal(float4 n)
{
    return float3(dot(n.xyz, SceneNormalRows[0].xyz),
                  dot(n.xyz, SceneNormalRows[1].xyz),
                  dot(n.xyz, SceneNormalRows[2].xyz));
}
float ScenePixelAlpha(float3 n)
{
    n *= rsqrt(max(dot(n,n),1e-20f));
    return saturate(SceneLight0.a*max(dot(n,-SceneDirection0.xyz),0) +
                    SceneLight1.a*max(dot(n,-SceneDirection1.xyz),0));
}
struct ScenePixelNOut {
    float4 pos:POSITION0; float4 colour:COLOR0;
    float4 r:TEXCOORD0; float4 s:TEXCOORD1;
    float3 n:TEXCOORD5;
#ifdef PSU_NATIVE_TABLE_FOG
    float2 fog:TEXCOORD6;
#endif
};
struct ScenePixelT1NOut {
    float4 pos:POSITION0; float4 colour:COLOR0;
    float4 uv:TEXCOORD0; float4 r:TEXCOORD1; float4 s:TEXCOORD2;
    float3 n:TEXCOORD5;
#ifdef PSU_NATIVE_TABLE_FOG
    float2 fog:TEXCOORD6;
#endif
};
ScenePixelNOut SceneNVSPixel(float4 p:POSITION0,float4 n:NORMAL0)
{
    float3 normal=ScenePixelNormal(n);
    SceneOut0 a=SceneMake0(p,float4(0,0,0,ScenePixelAlpha(normal)));
    ScenePixelNOut o; o.pos=a.pos; o.colour=a.colour;
    o.r=a.t0; o.s=a.t1; o.n=normal;
#ifdef PSU_NATIVE_TABLE_FOG
    o.fog=a.pos.zw;
#endif
    return o;
}
ScenePixelT1NOut SceneT1NVSPixel(float4 p:POSITION0,float4 n:NORMAL0,float4 uv:TEXCOORD0)
{
    float3 normal=ScenePixelNormal(n);
    SceneOut1 a=SceneMake1(p,float4(0,0,0,ScenePixelAlpha(normal)),SceneScroll0(uv));
    ScenePixelT1NOut o; o.pos=a.pos; o.colour=a.colour;
    o.uv=a.t0; o.r=a.t1; o.s=a.t2; o.n=normal;
#ifdef PSU_NATIVE_TABLE_FOG
    o.fog=a.pos.zw;
#endif
    return o;
}
#endif
