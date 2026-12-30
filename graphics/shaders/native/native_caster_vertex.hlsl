// Shared shadow/velocity VS reference. Native register rows, not a new motion history system.
float4 CasterNormal[3] : register(c4);
float4 CasterCurrentWorld[4] : register(c8);
float4 CasterClip[4] : register(c12);
float4 CasterPreviousWorld[4] : register(c16);
float4 CasterViewProjection[4] : register(c20);
float4 CasterPreviousPalette[16] : register(c39);
float4 CasterCurrentPalette[16] : register(c67);

float4 CasterRows(float4 p, float4 rows[4])
{
    return float4(dot(p, rows[0]), dot(p, rows[1]), dot(p, rows[2]), dot(p, rows[3]));
}
// Preserve the legacy weight gates and arithmetic order, including signed
// weights. The fourth row's W component is a temporary weight accumulator.
float4 CasterFourth(float3 w, float3 gate, float4 palette[16])
{
    float4 a = float4(w.x * palette[3].xyz, w.x);
    float4 b = a * gate.x;
    float4 c = float4(palette[7].xyz * w.y + b.xyz, gate.x * a.w + w.y);
    a = gate.x * -a + c;
    a = gate.y * a + b;
    b = float4(palette[11].xyz * w.z + a.xyz, a.w + w.z);
    b = -a + b;
    return gate.z * b + a;
}
float4 CasterBlendRow(float4 a, float4 b, float4 c, float4 d,
                     float3 w, float3 gate, float remainder, float fourth)
{
    float4 second = w.y * b * gate.y;
    float4 firstTwo = gate.x * (w.x * a) + second;
    float4 firstThree = gate.z * (w.z * c) + firstTwo;
    return fourth * (remainder * d) + firstThree;
}
float4 CasterSkin(float4 p, float3 w, float4 palette[16])
{
    float3 squared = w * w;
    float3 gate = float3(-squared.x < squared.x ? 1.0f : 0.0f,
                        -squared.y < squared.y ? 1.0f : 0.0f,
                        -squared.z < squared.z ? 1.0f : 0.0f);
    float4 last = CasterFourth(w, gate, palette);
    float remainder = 1.0f - last.w;
    float fourth = last.w < 9.99899983e-01f ? 1.0f : 0.0f;
    float4 row0 = CasterBlendRow(palette[0], palette[4], palette[8], palette[12], w, gate, remainder, fourth);
    float4 row1 = CasterBlendRow(palette[1], palette[5], palette[9], palette[13], w, gate, remainder, fourth);
    float4 row2 = CasterBlendRow(palette[2], palette[6], palette[10], palette[14], w, gate, remainder, fourth);
    last.xyz = fourth * (remainder * palette[15].xyz) + last.xyz;
    last.w = 1.0f;
    return float4(dot(p, row0), dot(p, row1), dot(p, row2), dot(p, last));
}
struct CasterOut
{
    float4 pos : POSITION0;
    float4 colour : COLOR0;
    float4 t0 : TEXCOORD0;
    float4 t1 : TEXCOORD1;
};
CasterOut CasterOutput(float4 clip, float4 value)
{
    CasterOut o;
    o.pos = clip;
    o.colour = (float4)0.0f;
    o.t0 = (float4)0.0f;
    o.t1 = value;
    return o;
}
CasterOut CasterShadowRigidVS(float4 p : POSITION0)
{
    float4 clip = CasterRows(p, CasterClip);
    return CasterOutput(clip, clip);
}
CasterOut CasterShadowBoneVS(float4 p : POSITION0, float4 weight : BLENDWEIGHT0)
{
    float4 clip = CasterRows(CasterSkin(p, weight.xyz, CasterCurrentPalette), CasterViewProjection);
    return CasterOutput(clip, clip);
}
CasterOut CasterVelocity(float4 current, float4 previous, float3 normal)
{
    float4 a = CasterRows(current, CasterViewProjection);
    float4 b = CasterRows(previous, CasterViewProjection);
    float3 n = float3(dot(normal, CasterNormal[0].xyz), dot(normal, CasterNormal[1].xyz), dot(normal, CasterNormal[2].xyz));
    float selectCurrent = dot(current.xyz - previous.xyz, n) > 0.0f ? 1.0f : 0.0f;
    // Preserve native MAD selection and reciprocal-then-multiply arithmetic.
    float4 clip = selectCurrent * (a - b) + b;
    float3 previousNDC = b.xyz * (1.0f / b.w);
    float3 delta = a.xyz * (1.0f / a.w) - previousNDC;
    return CasterOutput(clip, float4(delta + float3(0.5f, 0.5f, 0.0f), 1.0f));
}
CasterOut CasterVelocityRigidVS(float4 p : POSITION0, float4 n : NORMAL0)
{
    return CasterVelocity(CasterRows(p, CasterCurrentWorld), CasterRows(p, CasterPreviousWorld), n.xyz);
}
CasterOut CasterVelocityBoneVS(float4 p : POSITION0, float4 n : NORMAL0, float4 weight : BLENDWEIGHT0)
{
    return CasterVelocity(CasterSkin(p, weight.xyz, CasterCurrentPalette),
                          CasterSkin(p, weight.xyz, CasterPreviousPalette), n.xyz);
}
