// Prototype only. ps_3_0 entry points, separate source/destination textures.
// Host must provide D3D9-correct pixel-center UV, clamp+linear sampling,
// disable sRGB reads/writes and blend for intermediates, and preserve SDR
// composition semantics. Values here are in the selected working domain.
sampler2D Source : register(s0);
sampler2D Coarse : register(s1);
float4 SourceInfo : register(c0); // xy = reciprocal source dimensions; z = peak retention [0,1]
float4 CoarseInfo : register(c1); // xy = reciprocal coarse dimensions; z = coarse weight [0,1]
float4 BloomInfo : register(c2);  // x = environmental threshold; y = knee (>0); z = bloom strength
float3 Read(float2 uv) { return tex2D(Source, uv).rgb; }
float3 Extract(float3 c) {
    float l = dot(c, float3(0.2126,0.7152,0.0722));
    float k = max(BloomInfo.y, 1e-5);
    float soft = clamp(l - BloomInfo.x + k, 0, 2*k);
    float contribution = max(l-BloomInfo.x, soft*soft/(4*k));
    return c * saturate(contribution/max(l,1e-5));
}
float4 EnvironmentExtract(float2 uv:TEXCOORD0):COLOR0 { return float4(Extract(Read(uv)),0); }
// Normalized 13-tap low-pass for deeper levels. Peak retention only at
// extraction: repeated max filtering biases brightness and thickens details.
float4 Downsample(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy;
    float3 sum=Read(uv)*0.125;
    sum+=(Read(uv+float2(-2,0)*d)+Read(uv+float2(2,0)*d)
         +Read(uv+float2(0,-2)*d)+Read(uv+float2(0,2)*d))*0.0625;
    sum+=(Read(uv+float2(-2,-2)*d)+Read(uv+float2(2,-2)*d)
         +Read(uv+float2(-2,2)*d)+Read(uv+float2(2,2)*d))*0.03125;
    sum+=(Read(uv+float2(-1,-1)*d)+Read(uv+float2(1,-1)*d)
         +Read(uv+float2(-1,1)*d)+Read(uv+float2(1,1)*d))*0.125;
    return float4(sum,0);
}
// One-texel spread: fold the 1D tent at the actual subtexel phase.
// Naive +/-2/3 offsets are only equivalent at texel centres, not during
// upsampling. The four discrete coefficients below handle arbitrary phase.
void TentPair(float2 uv,float2 texel,out float2 lo,out float2 hi,out float2 wlo) {
    float2 pos=uv/texel-0.5;
    float2 base=floor(pos),t=pos-base;
    wlo=0.75-0.5*t;
    float2 whi=1-wlo;
    float2 l1=0.5-0.25*t,r1=0.25*t;
    lo=(base-0.5+l1/wlo)*texel;
    hi=(base+1.5+r1/whi)*texel;
}
float3 Tent4(sampler2D s,float2 uv,float2 texel) {
    float2 a,b,w;TentPair(uv,texel,a,b,w);
    return tex2D(s,a).rgb*(w.x*w.y)+tex2D(s,float2(b.x,a.y)).rgb*((1-w.x)*w.y)
         +tex2D(s,float2(a.x,b.y)).rgb*(w.x*(1-w.y))+tex2D(s,b).rgb*((1-w.x)*(1-w.y));
}
float3 CoarseTent(float2 uv) {
    if(SourceInfo.w>0.5) return Tent4(Coarse,uv,CoarseInfo.xy);
    float3 sum=0;
    [unroll] for(int y=-1;y<=1;y++) [unroll] for(int x=-1;x<=1;x++) {
        float w=(2-abs(x))*(2-abs(y));
        sum+=tex2D(Coarse,uv+float2(x,y)*CoarseInfo.xy*CoarseInfo.w).rgb*w;
    }
    return sum/16;
}
float4 Upsample(float2 uv:TEXCOORD0):COLOR0 {
    return float4(lerp(Read(uv),CoarseTent(uv),saturate(CoarseInfo.z)),0);
}
// In-place reconstruction: hardware SRCALPHA / INVSRCALPHA applies the
// same convex combination to the existing fine level. RGB writes only.
float4 UpsampleBlend(float2 uv:TEXCOORD0):COLOR0 {
    if(SourceInfo.w>0.5) return float4(Tent4(Source,uv,SourceInfo.xy),saturate(CoarseInfo.z));
    float3 sum=0;
    [unroll] for(int y=-1;y<=1;y++) [unroll] for(int x=-1;x<=1;x++) {
        float w=(2-abs(x))*(2-abs(y));
        sum+=tex2D(Source,uv+float2(x,y)*SourceInfo.xy*CoarseInfo.w).rgb*w;
    }
    return float4(sum/16,saturate(CoarseInfo.z));
}
// Preserve scene alpha; legacy final target clamps as before.
float4 Composite(float2 uv:TEXCOORD0):COLOR0 {
    float4 c=tex2D(Source,uv);c.rgb+=tex2D(Coarse,uv).rgb*BloomInfo.z;return c;
}

// Live environmental path: extract each tap before the reduction. This avoids
// averaging a bright, thin feature below threshold before extraction.
float4 ExtractDownsample(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy*0.5;
    float3 a=Extract(Read(uv+float2(-d.x,-d.y)));
    float3 b=Extract(Read(uv+float2( d.x,-d.y)));
    float3 c=Extract(Read(uv+float2(-d.x, d.y)));
    float3 e=Extract(Read(uv+float2( d.x, d.y)));
    return float4(lerp((a+b+c+e)*0.25,max(max(a,b),max(c,e)),saturate(SourceInfo.z)),0);
}
// Render with ONE, ONE and RGB write mask only. Do not bind the destination
// texture as a sampler. Fixed-function blending provides original SDR clamp.
float4 AddBloom(float2 uv:TEXCOORD0):COLOR0 {
    return float4(Read(uv)*BloomInfo.z,0);
}
struct FullscreenOut {float4 pos:POSITION;float2 uv:TEXCOORD0;};
FullscreenOut FullscreenVS(float3 p:POSITION,float2 uv:TEXCOORD0) {
    FullscreenOut o;o.pos=float4(p,1);o.uv=uv;return o;
}

// Display treatment is independent from the legacy blend domain. Treat the
// existing scene signal as an assumed CRT code value, decode to luminance,
// optionally adjust saturation, and encode for a reference sRGB display.
// This is a tunable approximation, not a measured PS2/CRT calibration.
float3 LinearToSRGB(float3 v) {
    v=saturate(v);
    return lerp(12.92*v,1.055*pow(max(v,0.0),1.0/2.4)-0.055,step(0.0031308,v));
}
float4 DisplayGrade(float2 uv:TEXCOORD0):COLOR0 {
    float4 c=tex2D(Source,uv);
    float3 l=pow(saturate(c.rgb),BloomInfo.x);
    float y=dot(l,float3(0.2126,0.7152,0.0722));
    l=lerp(y.xxx,l,BloomInfo.y);
    return float4(LinearToSRGB(l),c.a);
}
float4 DisplayCopy(float2 uv:TEXCOORD0):COLOR0 { return tex2D(Source,uv); }

// Port of the approved Bloom Lab. Work in the game's existing colour domain.
// SourceInfo.xy: source texel size (Gaussian: one-axis offset).
// CoarseInfo.z: reconstruction/shape mix; BloomInfo.w: authored glow gain.
// Authored glow has already been reduced once into a matching half-size buffer.
float4 OpticalExtract(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy*.5;
    float3 a=Extract(Read(uv+float2(-d.x,-d.y))), b=Extract(Read(uv+float2(d.x,-d.y)));
    float3 c=Extract(Read(uv+float2(-d.x,d.y))), e=Extract(Read(uv+d));
    float3 average=(a+b+c+e)*.25;
    float3 brightest=max(max(a,b),max(c,e));
    // SourceInfo.z is peak retention, matching the legacy extraction.
    return float4(lerp(average,brightest,saturate(SourceInfo.z))+tex2D(Coarse,uv).rgb*BloomInfo.w,0);
}
float4 OpticalGaussian(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy;
    float3 c=Read(uv)*.227027027;
    c+=(Read(uv+d*1.384615385)+Read(uv-d*1.384615385))*.316216216;
    c+=(Read(uv+d*3.230769231)+Read(uv-d*3.230769231))*.070270270;
    return float4(c,0);
}
float4 OpticalDownsample(float2 uv:TEXCOORD0):COLOR0 {
    if(SourceInfo.w>0.5) return float4(Read(uv),0);
    float2 d=SourceInfo.xy*.5;
    return float4((Read(uv+d)+Read(uv-d)+Read(uv+float2(d.x,-d.y))+Read(uv+float2(-d.x,d.y)))*.25,0);
}
// Same six-ray Gaussian profile. Pre-normalized constants, one shared
// centre fetch; no runtime exponentials or denominator accumulation.
float3 OpticalAxisSides(float2 uv,float2 d) {
    float3 c=0;
    c+=(Read(uv+d*1.0)+Read(uv-d*1.0))*0.0387041898;
    c+=(Read(uv+d*2.0)+Read(uv-d*2.0))*0.0337703845;
    c+=(Read(uv+d*3.0)+Read(uv-d*3.0))*0.0269049825;
    c+=(Read(uv+d*4.0)+Read(uv-d*4.0))*0.0195725813;
    c+=(Read(uv+d*5.0)+Read(uv-d*5.0))*0.0130011624;
    c+=(Read(uv+d*6.0)+Read(uv-d*6.0))*0.0078856036;
    c+=(Read(uv+d*7.0)+Read(uv-d*7.0))*0.0043672332;
    c+=(Read(uv+d*8.0)+Read(uv-d*8.0))*0.0022084955;
    return c;
}
float4 OpticalStreak(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy*2.8;
    float3 c=Read(uv)*0.1215122028;
    c+=OpticalAxisSides(uv,d*float2(1,0))+OpticalAxisSides(uv,d*float2(.5,.866025404))
       +OpticalAxisSides(uv,d*float2(-.5,.866025404));
    return float4(c,0);
}
float4 OpticalMix(float2 uv:TEXCOORD0):COLOR0 {
    // CoarseInfo.w is the spread radius multiplier, SourceInfo.w the user's
    // coarse weight, and CoarseInfo.z the per-pass reconstruction weight.
    float2 d=CoarseInfo.xy*CoarseInfo.w;
    float3 c=tex2D(Coarse,uv).rgb*.25;
    c+=(tex2D(Coarse,uv+float2(d.x,0))+tex2D(Coarse,uv-float2(d.x,0))
       +tex2D(Coarse,uv+float2(0,d.y))+tex2D(Coarse,uv-float2(0,d.y)))*.125;
    c+=(tex2D(Coarse,uv+d)+tex2D(Coarse,uv-d)
       +tex2D(Coarse,uv+float2(d.x,-d.y))+tex2D(Coarse,uv+float2(-d.x,d.y)))*.0625;
    return float4(lerp(Read(uv),c,saturate(CoarseInfo.z*SourceInfo.w)),0);
}
// Authored snapshot preserves native alpha for inspection; bloom uses RGB.
float4 GlowSnapshot(float2 uv:TEXCOORD0):COLOR0 {
    if(SourceInfo.w>0.5) return tex2D(Source,uv);
    float2 d=SourceInfo.xy*.5;
    return (tex2D(Source,uv+d)+tex2D(Source,uv-d)+tex2D(Source,uv+float2(d.x,-d.y))+tex2D(Source,uv+float2(-d.x,d.y)))*.25;
}

// GT7 tone curve and ICtCp blend adapted from Polyphony Digital SIGGRAPH 2025
// reference implementation (MIT); see graphics/GT7-LICENSE.txt.
float3 GT7To2020(float3 c) {
    return float3(dot(c,float3(.62740390,.32928304,.04331306)),
                  dot(c,float3(.06909729,.91954040,.01136231)),
                  dot(c,float3(.01639144,.08801331,.89559525)));
}
float3 GT7To709(float3 c) {
    return float3(dot(c,float3(1.66049100,-.58764114,-.07284986)),
                  dot(c,float3(-.12455047,1.13289990,-.00834942)),
                  dot(c,float3(-.01815076,-.10057890,1.11872966)));
}
float3 GT7Gamut(float3 c,float3 weights) {
    float y=clamp(dot(c,weights),0.0,250.0);
    float lo=min(c.r,min(c.g,c.b)),hi=max(c.r,max(c.g,c.b));
    float t=1.0;
    if(lo<0.0) t=min(t,y/max(y-lo,.000001));
    if(hi>250.0) t=min(t,(250.0-y)/max(hi-y,.000001));
    return y.xxx+(c-y.xxx)*t;
}
float3 GT7PQ(float3 nits) {
    float3 v=pow(saturate(nits/10000.0),.1593017578125);
    return pow((.8359375+18.8515625*v)/(1.0+18.6875*v),78.84375);
}
float3 GT7InvPQ(float3 p) {
    float3 v=pow(saturate(p),1.0/78.84375);
    return 10000.0*pow(max(v-.8359375,0.0)/(18.8515625-18.6875*v),1.0/.1593017578125);
}
float3 GT7ICtCp(float3 c) {
    float3 v=GT7PQ(float3(dot(c,float3(1688,2146,262)),dot(c,float3(683,2951,462)),dot(c,float3(99,309,3688)))/4096.0);
    return float3((v.x+v.y)*.5,dot(v,float3(6610,-13613,7003))/4096.0,dot(v,float3(17933,-17390,-543))/4096.0);
}
float3 GT7FromICtCp(float3 c) {
    float3 v=GT7InvPQ(float3(dot(c,float3(1,.00860904,.11102963)),dot(c,float3(1,-.00860904,-.11102963)),dot(c,float3(1,.56003134,-.32062717))));
    return float3(dot(v,float3(3.43660669,-2.50645212,.06984543)),dot(v,float3(-.79132956,1.98360045,-.19227089)),dot(v,float3(-.02594990,-.09891371,1.12486361)));
}
float3 GT7Curve(float3 x) {
    const float knee=111.0,mid=53.8,k=185.333333333;
    float3 w=smoothstep(0.0,mid,x);
    float3 toe=lerp(mid*pow(max(x,0.0)/mid,1.28),x,w);
    float3 shoulder=knee+k*(1.0-exp(-max(x-knee,0.0)/k));
    return lerp(toe,shoulder,step(knee,x));
}
float3 GT7SDR(float3 rgb) {
    float3 c=GT7To2020(max(rgb,0.0))*250.0;
    float3 skew=GT7Curve(c);
    float3 u=GT7ICtCp(c),v=GT7ICtCp(skew);
    float fade=1.0-smoothstep(.98,1.16,u.x/GT7PQ(float3(250,250,250)).x);
    float3 mapped=lerp(skew,GT7FromICtCp(float3(v.x,u.y*fade,u.z*fade)),.6);
    if(max(rgb.r,max(rgb.g,rgb.b))==min(rgb.r,min(rgb.g,rgb.b))) mapped=skew;
    mapped=GT7To709(GT7Gamut(mapped,float3(.2627,.6780,.0593)));
    return GT7Gamut(mapped,float3(.2126,.7152,.0722))/250.0;
}

// Native scene remains code-domain UNORM. Decode at each extraction tap,
// retain unbounded positive optical energy in FP16, and map only once.
// Threshold/knee controls remain code-value units; convert their endpoints.
float3 NativeDecode(float3 c,float gamma) { return pow(max(c,0.0),gamma); }
float3 LinearExtract(float3 code) {
    float gamma=SourceInfo.w;
    float3 c=NativeDecode(code,gamma);
    float t=pow(max(BloomInfo.x,0.0),gamma);
    float k=max(0.5*(pow(max(BloomInfo.x+BloomInfo.y,0.0),gamma)-
                     pow(max(BloomInfo.x-BloomInfo.y,0.0),gamma)),1e-5);
    float l=dot(c,float3(.2126,.7152,.0722));
    float s=clamp(l-t+k,0,2*k);
    return c*saturate(max(l-t,s*s/(4*k))/max(l,1e-5));
}
float4 LinearExtractDownsample(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy*.5;
    float3 a=LinearExtract(Read(uv+float2(-d.x,-d.y)));
    float3 b=LinearExtract(Read(uv+float2(d.x,-d.y)));
    float3 c=LinearExtract(Read(uv+float2(-d.x,d.y)));
    float3 e=LinearExtract(Read(uv+d));
    return float4(lerp((a+b+c+e)*.25,max(max(a,b),max(c,e)),saturate(SourceInfo.z)),0);
}
float4 LinearOpticalExtract(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=SourceInfo.xy*.5;
    float3 a=LinearExtract(Read(uv+float2(-d.x,-d.y)));
    float3 b=LinearExtract(Read(uv+float2(d.x,-d.y)));
    float3 c=LinearExtract(Read(uv+float2(-d.x,d.y)));
    float3 e=LinearExtract(Read(uv+d));
    return float4(lerp((a+b+c+e)*.25,max(max(a,b),max(c,e)),saturate(SourceInfo.z))+
        NativeDecode(tex2D(Coarse,uv).rgb,SourceInfo.w)*BloomInfo.w,0);
}
float3 MapLinear(float3 c) {
    float y=dot(c,float3(.2126,.7152,.0722));
    return LinearToSRGB(GT7SDR(max(lerp(y.xxx,c,BloomInfo.y),0.0)));
}
float4 GT7DisplayGrade(float2 uv:TEXCOORD0):COLOR0 {
    float4 c=tex2D(Source,uv);
    return float4(MapLinear(NativeDecode(c.rgb,BloomInfo.x)),c.a);
}
sampler2D BypassedGlow : register(s3);
float3 DirectGlow(float2 uv) {
    [branch] if(BloomInfo.w<=0) return 0;
    return NativeDecode(tex2D(BypassedGlow,uv).rgb,BloomInfo.x)*BloomInfo.w;
}
float4 LinearOpticalComposite(float2 uv:TEXCOORD0):COLOR0 {
    float4 c=tex2D(Source,uv);
    float3 lin=NativeDecode(c.rgb,BloomInfo.x)+tex2D(Coarse,uv).rgb*BloomInfo.z+DirectGlow(uv);
    return float4(MapLinear(lin),c.a);
}

// Diagnostic only: show the actual captured code-domain emitter RGB, or
// explicit black when no same-frame capture is available. No grade or gain.
float4 RawGlowView(float2 uv:TEXCOORD0):COLOR0 {
    [branch] if(BloomInfo.w<0.5) return float4(0,0,0,0);
    return float4(Read(uv),0);
}

/* 33^3 GT7 SDR cube, flattened into 33 adjacent 33x33 blue slices.
 * Alexa LogC EI1000 shaper (Unity-style), normalized from black to
 * linear 16. Bake and lookup share the precise toe and inverse.
 * Output entries are already sRGB code values; no second encoding. */
sampler2D GradeLUT : register(s2);
float3 GradeLogEncode(float3 x) {
    x=max(x,0);
    float3 code=lerp(5.301883*x+.092819,.244161*log10(5.555556*x+.047996)+.386036,step(.011361,x));
    return saturate((code-.092819)/0.7691067976);
}
float3 GradeLogDecode(float3 t) {
    float3 code=t*0.7691067976+.092819;
    return max(0,lerp((code-.092819)/5.301883,(pow(10,(code-.386036)/.244161)-.047996)/5.555556,
        step(5.301883*.011361+.092819,code)));
}
float4 GT7BakeLUT(float2 uv:TEXCOORD0):COLOR0 {
    float2 p=min(floor(uv*float2(1089,33)),float2(1088,32));
    float b=floor(p.x/33);
    float3 c=GradeLogDecode(float3(p.x-b*33,p.y,b)/32);
    return float4(LinearToSRGB(GT7SDR(c)),1);
}
float3 MapLinearLUT(float3 c) {
    float y=dot(c,float3(.2126,.7152,.0722));
    float3 p=GradeLogEncode(max(lerp(y.xxx,c,BloomInfo.y),0))*32;
    float b=floor(p.b), next=min(b+1,32);
    float2 a=float2(p.r+b*33+.5,p.g+.5)/float2(1089,33);
    float2 z=float2(p.r+next*33+.5,p.g+.5)/float2(1089,33);
    return lerp(tex2D(GradeLUT,a).rgb,tex2D(GradeLUT,z).rgb,p.b-b);
}
float4 GT7DisplayLUT(float2 uv:TEXCOORD0):COLOR0 {
    float4 c=tex2D(Source,uv);
    return float4(MapLinearLUT(NativeDecode(c.rgb,BloomInfo.x)),c.a);
}
float4 LinearOpticalLUT(float2 uv:TEXCOORD0):COLOR0 {
    float4 c=tex2D(Source,uv);
    return float4(MapLinearLUT(NativeDecode(c.rgb,BloomInfo.x)+tex2D(Coarse,uv).rgb*BloomInfo.z+DirectGlow(uv)),c.a);
}

float4 GlowAdd(float2 uv:TEXCOORD0):COLOR0 {
    return float4(Read(uv)*BloomInfo.w,0);
}
