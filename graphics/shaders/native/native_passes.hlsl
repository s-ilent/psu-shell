// Shared SM3 reference passes. Preserve the archived native register ABI.
// Select entry points separately; no new effects or tone mapping here.
// Glare offsets are the eight *archived* vectors, not the unverified PC upload layout.
sampler2D NativeSource0 : register(s0);
sampler2D NativeSource1 : register(s1);
float4 NativeGlareOffset[8] : register(c0);

float4 NativeWhitePS() : COLOR0
{
    return (float4)1.0f;
}

float4 NativeDepthPS(float4 clip : TEXCOORD1) : COLOR0
{
    // Native reciprocal followed by multiply, replicated to all channels.
    float depth = (1.0f / clip.w) * clip.z;
    return (float4)depth;
}

float4 NativeVelocityPS(float4 encoded : TEXCOORD1) : COLOR0
{
    return encoded;
}

float4 NativeGlareFirstPS(float2 uv : TEXCOORD0) : COLOR0
{
    float4 peak = (float4)0.0f;
    [unroll] for (int i = 0; i < 8; ++i)
        peak = max(peak, tex2D(NativeSource0, uv - NativeGlareOffset[i].xy));
    return peak;
}

float4 NativeFilterFour(sampler2D source, float2 uv, float2 delta,
                        float a, float b, float c)
{
    float4 sum = tex2D(source, uv);
    sum += tex2D(source, delta * a + uv);
    sum += tex2D(source, delta * b + uv);
    sum += tex2D(source, delta * c + uv);
    return sum;
}

float4 NativeGlareSecondPS(float2 uv : TEXCOORD0) : COLOR0
{
    float2 delta = tex2D(NativeSource0, uv).xy - 0.5f;
    return NativeFilterFour(NativeSource1, uv, delta, 3.33333343e-01f,
                            6.66666687e-01f, 1.0f) * 0.25f;
}

float4 NativeVelocityMapPS(float2 uv : TEXCOORD0) : COLOR0
{
    float2 delta = tex2D(NativeSource1, uv).xy - 0.5f;
    float4 sum = NativeFilterFour(NativeSource0, uv, delta, 1.11111112e-01f,
                                  2.22222224e-01f, 3.33333343e-01f);
    sum += tex2D(NativeSource0, delta * 4.44444448e-01f + uv);
    return sum * 2.00000003e-01f;
}

struct NativeScreenXY
{
    float4 position : POSITION0;
    float4 colour : COLOR0;
    float2 uv : TEXCOORD0;
};
struct NativeScreenXYZW
{
    float4 position : POSITION0;
    float4 colour : COLOR0;
    float4 uv : TEXCOORD0;
};
NativeScreenXY NativeScreenXYVS(float4 position : POSITION0, float4 colour : COLOR0,
                                float4 uv : TEXCOORD0)
{
    NativeScreenXY result;
    result.position = position;
    result.colour = saturate(colour);
    result.uv = uv.xy;
    return result;
}
NativeScreenXYZW NativeScreenXYZWVS(float4 position : POSITION0, float4 colour : COLOR0,
                                    float4 uv : TEXCOORD0)
{
    NativeScreenXYZW result;
    result.position = position;
    result.colour = saturate(colour);
    result.uv = uv;
    return result;
}
