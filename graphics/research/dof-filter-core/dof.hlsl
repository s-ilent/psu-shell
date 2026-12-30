// PSU 360-inspired background DoF, D3D9 SM3. No native game source copied.
// Host must supply a complete same-frame device-depth snapshot (R), validity (G).
// Depth sampler is POINT, clamp, no sRGB. Colour samplers clamp, no sRGB;
// Prepare uses POINT, other colour inputs LINEAR when supported.
// c0.xy = offset step in UV; c1.xyz = threshold, slope, cap.
// c2.xy = full-resolution inverse size, c2.zw = confidence thresholds.
// c4..20 horizontal complex weights, c21..37 projected vertical weights.
float4 StepUV : register(c0);
float4 DepthProfile : register(c1);
float4 Geometry : register(c2);
float4 HWeights[17] : register(c4);
float4 VWeights[17] : register(c21);
sampler2D S0 : register(s0);
sampler2D S1 : register(s1);
sampler2D S2 : register(s2);
sampler2D S3 : register(s3);
struct FSInput { float3 pos : POSITION0; float2 uv : TEXCOORD0; };
struct FSOutput { float4 pos : POSITION0; float2 uv : TEXCOORD0; };
FSOutput DofVS(FSInput v) {
    FSOutput o; o.pos=float4(v.pos,1); o.uv=v.uv; return o;
}
float Ramp(float2 d) {
    return (DepthProfile.w >= 0.5 || d.y >= 0.5) ? clamp((d.x-DepthProfile.x)*DepthProfile.y,0,DepthProfile.z) : 0;
}
float Alpha(float2 d) { float a=Ramp(d); return a*a*a; }
float4 ClassicBlur(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=0;
    [unroll] for(int y=-1;y<=1;++y) {
        [unroll] for(int x=-1;x<=1;++x) {
            a+=tex2D(S0,uv+float2(x,y)*StepUV.xy)*((2-abs(x))*(2-abs(y)));
        }
    }
    return a/16;
}
float4 ClassicComposite(float2 uv:TEXCOORD0):COLOR0 {
    return float4(tex2D(S0,uv).rgb,Alpha(tex2D(S1,uv).rg));
}
// Downsample masked, premultiplied RGB and coverage. Reject foreground before
// filtering instead of blurring its colour into distant background pixels.
float4 Prepare(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=0;
    [unroll] for(int y=0;y<2;++y) {
        [unroll] for(int x=0;x<2;++x) {
            float2 p=uv+(float2(x,y)-0.5)*Geometry.xy;
            float m=Ramp(tex2D(S1,p).rg);
            a+=float4(tex2D(S0,p).rgb*m,m);
        }
    }
    return a*0.25;
}
struct Complex1 { float4 r:COLOR0; float4 i:COLOR1; };
struct Complex2 { float4 r:COLOR0; float4 i:COLOR1; float4 r2:COLOR2; float4 i2:COLOR3; };
Complex1 DiskH1(float2 uv:TEXCOORD0) {
    Complex1 o; o.r=0; o.i=0;
    [unroll] for(int j=0;j<17;++j) {
        float4 s=tex2D(S0,uv+float2((j-8)*StepUV.x,0));
        o.r+=s*HWeights[j].x; o.i+=s*HWeights[j].y;
    }
    return o;
}
Complex2 DiskH2(float2 uv:TEXCOORD0) {
    Complex2 o; o.r=0; o.i=0; o.r2=0; o.i2=0;
    [unroll] for(int j=0;j<17;++j) {
        float4 s=tex2D(S0,uv+float2((j-8)*StepUV.x,0));
        o.r+=s*HWeights[j].x; o.i+=s*HWeights[j].y;
        o.r2+=s*HWeights[j].z; o.i2+=s*HWeights[j].w;
    }
    return o;
}
// Signed coverage may be near zero at silhouettes. Fade out the blur there.
// Output is premultiplied by confidence for a safe bilinear upsample.
float4 Normalize(float4 a) {
    float confidence=smoothstep(Geometry.z,Geometry.w,a.a);
    float3 rgb=max(0,a.rgb/max(a.a,Geometry.z));
    return float4(rgb*confidence,confidence);
}
float4 DiskV1(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=0;
    [unroll] for(int j=0;j<17;++j) {
        float2 p=uv+float2(0,(j-8)*StepUV.y);
        a+=tex2D(S0,p)*VWeights[j].x+tex2D(S1,p)*VWeights[j].y;
    }
    return Normalize(a);
}
float4 DiskV2(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=0;
    [unroll] for(int j=0;j<17;++j) {
        float2 p=uv+float2(0,(j-8)*StepUV.y);
        a+=tex2D(S0,p)*VWeights[j].x+tex2D(S1,p)*VWeights[j].y;
        a+=tex2D(S2,p)*VWeights[j].z+tex2D(S3,p)*VWeights[j].w;
    }
    return Normalize(a);
}
float4 DiskComposite(float2 uv:TEXCOORD0):COLOR0 {
    float4 b=tex2D(S0,uv);
    return float4(b.rgb/max(b.a,1e-6),Alpha(tex2D(S1,uv).rg)*b.a);
}

 // Reduce masked colour and coverage, never normalized blur colour.
float4 ReducePrepared(float2 uv:TEXCOORD0):COLOR0 {
    // Exact 2:1 reduction: four texel centres form one bilinear footprint.
    [branch] if(StepUV.x>0.5) return tex2D(S0,uv);
    float2 d=StepUV.zw*0.5;
    return (tex2D(S0,uv+float2(-d.x,-d.y))+tex2D(S0,uv+float2(d.x,-d.y))+
            tex2D(S0,uv+float2(-d.x,d.y))+tex2D(S0,uv+float2(d.x,d.y)))*0.25;
}
// Interpolate premultiplied confidence, then normalize once.
float4 MultiComposite(float2 uv:TEXCOORD0):COLOR0 {
    float2 d=tex2D(S1,uv).rg;
    float t=smoothstep(0.35,0.9,Ramp(d)/max(DepthProfile.z,1e-6));
    float4 b=lerp(tex2D(S0,uv),tex2D(S2,uv),t);
    return float4(b.rgb/max(b.a,1e-6),Alpha(d)*b.a);
}

Complex1 DiskH1Fold9(float2 uv:TEXCOORD0) {
    Complex1 o; o.r=0;o.i=0;
    [unroll] for(int j=0;j<9;++j) {
        float4 s=tex2D(S0,uv+float2((j-4)*StepUV.x,0));
        o.r+=s*HWeights[j].x;
        o.i+=s*HWeights[j].y;
    }
    return o;
}

Complex1 DiskH1Fold13(float2 uv:TEXCOORD0) {
    Complex1 o; o.r=0;o.i=0;
    [unroll] for(int j=0;j<13;++j) {
        float4 s=tex2D(S0,uv+float2((j-6)*StepUV.x,0));
        o.r+=s*HWeights[j].x;
        o.i+=s*HWeights[j].y;
    }
    return o;
}

Complex2 DiskH2Fold9(float2 uv:TEXCOORD0) {
    Complex2 o; o.r=0;o.i=0;o.r2=0;o.i2=0;
    [unroll] for(int j=0;j<9;++j) {
        float4 s=tex2D(S0,uv+float2((j-4)*StepUV.x,0));
        o.r+=s*HWeights[j].x;
        o.i+=s*HWeights[j].y;
        o.r2+=s*HWeights[j].z;
        o.i2+=s*HWeights[j].w;
    }
    return o;
}

Complex2 DiskH2Fold13(float2 uv:TEXCOORD0) {
    Complex2 o; o.r=0;o.i=0;o.r2=0;o.i2=0;
    [unroll] for(int j=0;j<13;++j) {
        float4 s=tex2D(S0,uv+float2((j-6)*StepUV.x,0));
        o.r+=s*HWeights[j].x;
        o.i+=s*HWeights[j].y;
        o.r2+=s*HWeights[j].z;
        o.i2+=s*HWeights[j].w;
    }
    return o;
}

float4 DiskV1Pair9(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=tex2D(S0,uv)*HWeights[0].x+tex2D(S1,uv)*HWeights[0].y;
    [unroll] for(int j=0;j<4;++j) {
        float4 d=HWeights[1+2*j]*StepUV.y,w=HWeights[2+2*j];
        a+=(tex2D(S0,uv+float2(0,d.x))+tex2D(S0,uv-float2(0,d.x)))*w.x;
        a+=(tex2D(S1,uv+float2(0,d.y))+tex2D(S1,uv-float2(0,d.y)))*w.y;
    }
    return Normalize(a);
}

float4 DiskV1Pair13(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=tex2D(S0,uv)*HWeights[0].x+tex2D(S1,uv)*HWeights[0].y;
    [unroll] for(int j=0;j<6;++j) {
        float4 d=HWeights[1+2*j]*StepUV.y,w=HWeights[2+2*j];
        a+=(tex2D(S0,uv+float2(0,d.x))+tex2D(S0,uv-float2(0,d.x)))*w.x;
        a+=(tex2D(S1,uv+float2(0,d.y))+tex2D(S1,uv-float2(0,d.y)))*w.y;
    }
    return Normalize(a);
}

float4 DiskV2Pair9(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=tex2D(S0,uv)*HWeights[0].x+tex2D(S1,uv)*HWeights[0].y+tex2D(S2,uv)*HWeights[0].z+tex2D(S3,uv)*HWeights[0].w;
    [unroll] for(int j=0;j<4;++j) {
        float4 d=HWeights[1+2*j]*StepUV.y,w=HWeights[2+2*j];
        a+=(tex2D(S0,uv+float2(0,d.x))+tex2D(S0,uv-float2(0,d.x)))*w.x;
        a+=(tex2D(S1,uv+float2(0,d.y))+tex2D(S1,uv-float2(0,d.y)))*w.y;
        a+=(tex2D(S2,uv+float2(0,d.z))+tex2D(S2,uv-float2(0,d.z)))*w.z;
        a+=(tex2D(S3,uv+float2(0,d.w))+tex2D(S3,uv-float2(0,d.w)))*w.w;
    }
    return Normalize(a);
}

float4 DiskV2Pair13(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=tex2D(S0,uv)*HWeights[0].x+tex2D(S1,uv)*HWeights[0].y+tex2D(S2,uv)*HWeights[0].z+tex2D(S3,uv)*HWeights[0].w;
    [unroll] for(int j=0;j<6;++j) {
        float4 d=HWeights[1+2*j]*StepUV.y,w=HWeights[2+2*j];
        a+=(tex2D(S0,uv+float2(0,d.x))+tex2D(S0,uv-float2(0,d.x)))*w.x;
        a+=(tex2D(S1,uv+float2(0,d.y))+tex2D(S1,uv-float2(0,d.y)))*w.y;
        a+=(tex2D(S2,uv+float2(0,d.z))+tex2D(S2,uv-float2(0,d.z)))*w.z;
        a+=(tex2D(S3,uv+float2(0,d.w))+tex2D(S3,uv-float2(0,d.w)))*w.w;
    }
    return Normalize(a);
}

float4 DiskV1Pair15(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=tex2D(S0,uv)*HWeights[0].x+tex2D(S1,uv)*HWeights[0].y;
    [unroll] for(int j=0;j<7;++j) {
        float4 d=HWeights[1+2*j]*StepUV.y,w=HWeights[2+2*j];
        a+=(tex2D(S0,uv+float2(0,d.x))+tex2D(S0,uv-float2(0,d.x)))*w.x;
        a+=(tex2D(S1,uv+float2(0,d.y))+tex2D(S1,uv-float2(0,d.y)))*w.y;
    }
    return Normalize(a);
}

float4 DiskV2Pair15(float2 uv:TEXCOORD0):COLOR0 {
    float4 a=tex2D(S0,uv)*HWeights[0].x+tex2D(S1,uv)*HWeights[0].y+tex2D(S2,uv)*HWeights[0].z+tex2D(S3,uv)*HWeights[0].w;
    [unroll] for(int j=0;j<7;++j) {
        float4 d=HWeights[1+2*j]*StepUV.y,w=HWeights[2+2*j];
        a+=(tex2D(S0,uv+float2(0,d.x))+tex2D(S0,uv-float2(0,d.x)))*w.x;
        a+=(tex2D(S1,uv+float2(0,d.y))+tex2D(S1,uv-float2(0,d.y)))*w.y;
        a+=(tex2D(S2,uv+float2(0,d.z))+tex2D(S2,uv-float2(0,d.z)))*w.z;
        a+=(tex2D(S3,uv+float2(0,d.w))+tex2D(S3,uv-float2(0,d.w)))*w.w;
    }
    return Normalize(a);
}
