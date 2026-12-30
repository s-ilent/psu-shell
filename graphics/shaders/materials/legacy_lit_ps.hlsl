// Legacy light/material values deliberately remain in their original SDR space.
float4 Diffuse : register(c0);
float4 Ambient : register(c1);
float4 Specular : register(c2);
float4 Emissive : register(c3);
float4 GlobalAmbient : register(c4);
float4 Flags : register(c5); // light count, spec enable, power, local viewer
float4 FogColor : register(c6);
float4 FogParams : register(c7); // start, end, density, table mode
float4 FogFlags : register(c8); // fog enabled, w fog, vertex mode, normal debug
// Six rows per light: diffuse, ambient, specular, eye-space position/type,
// eye-space direction/range, attenuation coefficients.
float4 LightData[48] : register(c9);
float4 Combiner : register(c57); // mode, first UV, second UV
float4 ThirdColor : register(c58); // op, arg1, arg2, UV
float4 ThirdAlpha : register(c59); // op, arg1, arg2, needs texture
sampler2D Third : register(s2);
float4 StageArg(float which,float4 diffuse,float4 current,float4 tex) {
    return which==0?diffuse:which==1?current:tex;
}
float AlphaOp(float op,float a,float b,float t) {
    if(op==2)return a;
    if(op==3)return b;
    if(op==4)return a*b;
    if(op==7)return a+b;
    if(op==10)return a-b;
    if(op==11)return a+b*(1-a);
    return lerp(b,a,t); // BLENDTEXTUREALPHA
}
sampler2D Base : register(s0);
sampler2D Layer : register(s1);
#include "ao_lookup.hlsl"
float Fog(float z,float4 p) {
    if(p.w==1) return saturate(exp(-p.z*z));
    if(p.w==2) {float t=p.z*z;return saturate(exp(-t*t));}
    if(p.w==3) return saturate((p.y-z)/max(p.y-p.x,1e-6));
    return 1;
}
// Jimenez et al., Practical Real-Time Strategies for Accurate Indirect Occlusion (2016).
// Albedo is an approximate linear reflectance, not already lit scene colour.
float3 gtaoMultiBounce(float visibility,float3 albedo) {
    float v=saturate(visibility);
    float3 a=2.0404*albedo-0.3324;
    float3 b=-4.7951*albedo+0.6417;
    float3 c=2.7552*albedo+0.6903;
    return saturate(max(v,((v*a+b)*v+c)*v));
}
// Material variant only. Lane vectors select organic, CAST, hair, eyes.
// Other palette families intentionally contribute zero.
sampler2D CharacterMask : register(s3);
float4 MaterialCounts : register(c62);
float4 MaterialLane[12] : register(c63);
float3 MaterialRangeWeights(float v,float n) {
    v=saturate(v)*255;
    if(n==1)return float3(v/255,0,0);
    if(n==2)return saturate(float3(min(v/128,(255-v)/127),(v-128)/127,0));
    if(n==3)return saturate(float3(min(v,170-v),min(v-85,255-v),v-170)/85);
    return 0;
}
float4 MaterialWeights(float4 uv) {
    float4 m=tex2D(CharacterMask,Combiner.y!=0?uv.zw:uv.xy);
    float3 r=MaterialRangeWeights(m.r,MaterialCounts.x),g=MaterialRangeWeights(m.g,MaterialCounts.y);
    float3 b=MaterialRangeWeights(m.b,MaterialCounts.z),a=MaterialRangeWeights(m.a,MaterialCounts.w);
    float4 w=r.x*MaterialLane[0]+r.y*MaterialLane[1]+r.z*MaterialLane[2]+
             g.x*MaterialLane[3]+g.y*MaterialLane[4]+g.z*MaterialLane[5]+
             b.x*MaterialLane[6]+b.y*MaterialLane[7]+b.z*MaterialLane[8]+
             a.x*MaterialLane[9]+a.y*MaterialLane[10]+a.z*MaterialLane[11];
    return w/max(1,dot(w,float4(1,1,1,1)));
}
// Shared alpha/texture inputs for colour shading and geometry-only coverage.
struct LitInputs {float4 tex,layer,third;float alpha;};
LitInputs SampleLitInputs(float4 uv,bool geometryOnly) {
    LitInputs o;
    o.tex=tex2D(Base,Combiner.y!=0?uv.zw:uv.xy);
    o.layer=0;o.third=0;
    if(Combiner.x==1||(!geometryOnly&&Combiner.x==3))o.layer=tex2D(Layer,Combiner.z!=0?uv.zw:uv.xy);
    o.alpha=(Combiner.x==0||Combiner.x==2)?saturate(Diffuse.a)*o.tex.a:Combiner.x==1?o.layer.a+o.tex.a*(1-o.layer.a):o.tex.a;
    if(ThirdColor.x!=0) {
        bool alphaNeedsTexture=ThirdAlpha.x==13||(ThirdAlpha.x!=3&&ThirdAlpha.y==2)||(ThirdAlpha.x!=2&&ThirdAlpha.z==2);
        if(ThirdAlpha.w!=0&&(!geometryOnly||alphaNeedsTexture))o.third=tex2D(Third,ThirdColor.w!=0?uv.zw:uv.xy);
        float4 diffuse=float4(0,0,0,saturate(Diffuse.a));
        float4 current=float4(0,0,0,saturate(o.alpha));
        o.alpha=saturate(AlphaOp(ThirdAlpha.x,StageArg(ThirdAlpha.y,diffuse,current,o.third).a,StageArg(ThirdAlpha.z,diffuse,current,o.third).a,o.third.a));
    }
    return o;
}
float4 EncodeLitGeometry(float3 n,float3 eye,float alpha) {
    float2 oct=n.xy/max(abs(n.x)+abs(n.y)+abs(n.z),1e-20);
    if(n.z<0) oct=(1-abs(oct.yx))*float2(oct.x>=0?1:-1,oct.y>=0?1:-1);
    return float4(oct*0.5+0.5,abs(eye.z),saturate(alpha));
}
// A separate compiled entry: no light loop, specular, fog, AO or skin mask.
// Live opaque geometry never consumes the alpha channel.
float4 LitOpaqueGeometryPS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1):COLOR0 {
    return EncodeLitGeometry(unit(normal),eye,1);
}
float4 LitGeometryPS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2):COLOR0 {
    return EncodeLitGeometry(unit(normal),eye,SampleLitInputs(uv,true).alpha);
}
float4 ShadeInputs(float3 eye,float3 normal,float3 fog,float ao,float4 material,bool enhanced,LitInputs sampled) {
    float3 n=unit(normal);
    float4 tex=sampled.tex,layer=sampled.layer;
    float alpha=sampled.alpha;
    [branch] if(FogFlags.w==1)return float4(n*0.5+0.5,saturate(alpha));
    [branch] if(FogFlags.w==2){float d=saturate(log2(1+abs(eye.z))/12.0);return float4(d,d,d,saturate(alpha));}
    [branch] if(FogFlags.w==3)return EncodeLitGeometry(n,eye,alpha);
    
    // Legacy texture RGB is only a reflectance proxy (no independent albedo).
    // Squaring the bounded SDR sample is a conservative approximate linearization.
    // Do not alter native material colour, direct light, specular or emissive.
    float3 rho=saturate(tex.rgb);
    float3 visibility=gtaoMultiBounce(ao,rho*rho);
    float3 diff=Emissive.rgb+visibility*Ambient.rgb*GlobalAmbient.rgb,spec=0;
    float3 viewer=Flags.w!=0?unit(-eye):float3(0,0,1);
    // First test profile: inexpensive direct-light wrapping, not true SSS.
    // No emission, new specular lobe, normal perturbation or alpha change.
    float3 spread=float3(dot(material,float4(.90,.28,.43,.65)),
                         dot(material,float4(.55,.28,.43,.65)),
                         dot(material,float4(.30,.28,.43,.65)));
    float edge=1-saturate(dot(n,viewer));
    float rim=edge*edge*edge*dot(material,float4(.08,.24,.12,.03));
    [unroll] for(int i=0;i<8;i++) { if(i<(int)Flags.x) {
        int j=i*6;
        float4 ld=LightData[j],la=LightData[j+1],ls=LightData[j+2],lp=LightData[j+3],lr=LightData[j+4],at=LightData[j+5];
        float3 delta=lp.xyz-eye;float distance=length(delta);
        float3 l=lp.w==3?unit(-lr.xyz):unit(delta);
        float a=lp.w==3?1:(distance<=lr.w?rcp(max(dot(at.xyz,float3(1,distance,distance*distance)),1e-6)):0);
        float ndl=dot(n,l);
        float3 direct=max(ndl,0);
        if(enhanced) {
            float wrapped=saturate((ndl+.35)/1.35);
            direct=saturate(direct+spread*(wrapped-direct)+rim*direct);
        }
        diff+=a*(visibility*Ambient.rgb*la.rgb+Diffuse.rgb*ld.rgb*direct);
        if(Flags.y!=0&&ndl>0)spec+=a*Specular.rgb*ls.rgb*pow(max(dot(n,unit(l+viewer)),0),max(Flags.z,1e-6));
    }}
    float3 rgb=saturate(diff)*tex.rgb;
    if(Combiner.x==1) rgb=lerp(tex.rgb,layer.rgb,layer.a);
    if(Combiner.x==3) rgb=saturate(tex.rgb-layer.rgb);
    if(ThirdColor.x!=0) {
        float4 t=sampled.third;
        float4 current=saturate(float4(rgb,alpha));
        float4 diffuse=float4(saturate(diff),saturate(Diffuse.a));
        float3 a=StageArg(ThirdColor.y,diffuse,current,t).rgb;
        float3 b=StageArg(ThirdColor.z,diffuse,current,t).rgb;
        rgb=saturate(ThirdColor.x==4?a*b:lerp(b,a,t.a));
    }
    float4 c=float4(rgb+saturate(spec),alpha);
    if(FogFlags.x!=0){float f=FogParams.w!=0?Fog(FogFlags.y!=0?fog.y:fog.x/max(fog.y,1e-6),FogParams):fog.z;c.rgb=lerp(FogColor.rgb,saturate(c.rgb),saturate(f));}
    return saturate(c);
}

float4 Shade(float3 eye,float3 normal,float4 uv,float3 fog,float ao,float4 material,bool enhanced) {
    return ShadeInputs(eye,normal,fog,ao,material,enhanced,SampleLitInputs(uv,false));
}
float4 LitPS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2,float3 fog:TEXCOORD3):COLOR0 {
    return Shade(eye,normal,uv,fog,1,0,false);
}
float4 LitAOPS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2,float3 fog:TEXCOORD3,float2 pixel:VPOS):COLOR0 {
    return Shade(eye,normal,uv,fog,AOAt(pixel,eye,unit(normal)),0,false);
}

// Live replacement only: equality against native depth is set by the host.
// The auxiliary geometry must also match this sample. Keep partial-alpha
// surfaces untouched rather than blending the same material a second time.

// SM3 TEXKILL tests all live lanes on some drivers. Use explicit positive
// filler lanes, preserving both early geometry rejection and alpha order.
float4 LitAOReplacePS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2,float3 fog:TEXCOORD3,float2 pixel:VPOS):COLOR0 {
    float3 n=unit(normal);
#if defined(PSU_FORWARD_AO)
    float visibility=ForwardVisibility(eye,n,pixel);
    LitInputs sampled=SampleLitInputs(uv,false);
#else
    float z=abs(eye.z);
    float4 g=tex2Dlod(FullGeometry,float4((floor(pixel+.5)+.5)/AOGrid.xy,0,0));
    clip(float4(g.b>0 && abs(g.b-z)<=max(.05,z*.0015) && dot(n,DecodeNormal(g.rg))>=.95 ? 1:-1,1,1,1));
    LitInputs sampled=SampleLitInputs(uv,false);
    if(AOPolicy.x>0)clip(float4(saturate(sampled.alpha)-0.999999,1,1,1));
    float visibility=AOAt(pixel,eye,n);
#endif
    return ShadeInputs(eye,normal,fog,visibility,0,false,sampled);
}

// Lit alpha-blended effect path. Reproduce the observed GREATER/zero test
// against the original alpha BEFORE attenuating it for the soft intersection.
float4 LitSoftPS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2,float3 fog:TEXCOORD3,float2 pixel:VPOS):COLOR0 {
    float4 c=Shade(eye,normal,uv,fog,1,0,false);
    if(AOPolicy.x>0)clip(float4(c.a>0?1:-1,1,1,1));
    float4 g=tex2Dlod(FullGeometry,float4((floor(pixel+.5)+.5)/AOGrid.xy,0,0));
    float z=AOPolicy.z<0?(g.r<1&&g.r>=0?AOPolicy.z/min(g.r-AOPolicy.w,-1e-8):0):g.b;
    float radius=lerp(.6,2.4,sqrt(saturate(dot(c.rgb,float3(.2126,.7152,.0722)))));
    float fade=(z>0&&abs(eye.z)>0)?smoothstep(0,radius,z-abs(eye.z)):1;
    c.a*=fade;if(AOPolicy.y>0)c.rgb*=fade;
    return c;
}

float4 LitMaterialPS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2,float3 fog:TEXCOORD3):COLOR0 {
    return Shade(eye,normal,uv,fog,1,MaterialWeights(uv),true);
}
float4 LitMaterialAOReplacePS(float3 eye:TEXCOORD0,float3 normal:TEXCOORD1,float4 uv:TEXCOORD2,float3 fog:TEXCOORD3,float2 pixel:VPOS):COLOR0 {
    float3 n=unit(normal);
#if defined(PSU_FORWARD_AO)
    float visibility=ForwardVisibility(eye,n,pixel);
    LitInputs sampled=SampleLitInputs(uv,false);
#else
    float z=abs(eye.z);
    float4 g=tex2Dlod(FullGeometry,float4((floor(pixel+.5)+.5)/AOGrid.xy,0,0));
    clip(float4(g.b>0 && abs(g.b-z)<=max(.05,z*.0015) && dot(n,DecodeNormal(g.rg))>=.95 ? 1:-1,1,1,1));
    LitInputs sampled=SampleLitInputs(uv,false);
    if(AOPolicy.x>0)clip(float4(saturate(sampled.alpha)-0.999999,1,1,1));
    float visibility=AOAt(pixel,eye,n);
#endif
    return ShadeInputs(eye,normal,fog,visibility,MaterialWeights(uv),true,sampled);
}

// World receiver for vertex-colour/fixed-function and identified native
// programmable surfaces. Preserve the native opaque scene's baked lighting,
// projected shadows and fog. This is not an ambient/direct decomposition.
sampler2D WorldScene : register(s6);
float3 WorldFaceNormal(float3 eye) {
    float3 n=unit(cross(ddx(eye),ddy(eye)));
    return dot(n,eye)>0?-n:n;
}
float WorldVisibility(float3 eye,float alpha,float2 pixel) {
    float3 n=WorldFaceNormal(eye);
#if defined(PSU_FORWARD_AO)
    return lerp(1,saturate(ForwardVisibility(eye,n,pixel)),.65);
#else
    float z=abs(eye.z);
    float2 p=floor(pixel+.5);
    float4 g=tex2Dlod(FullGeometry,float4((p+.5)/AOGrid.xy,0,0));
    clip(float4(g.b>0 && abs(g.b-z)<=max(.05,z*.0015) && dot(n,DecodeNormal(g.rg))>=.95 ? 1:-1, AOPolicy.x>0?alpha-0.999999:1,1,1));
    // A resolved MSAA source cannot recover individual covered samples.
    // Exclude depth/normal discontinuities rather than replacing silhouettes.
    if(AOPolicy.y>0) {
        clip(float4(all(p>=1)&&all(p<AOGrid.xy-1)?1:-1,1,1,1));
        [unroll] for(int i=0;i<4;i++){
            float2 off=i==0?float2(-1,0):i==1?float2(1,0):i==2?float2(0,-1):float2(0,1);
            float4 k=tex2Dlod(FullGeometry,float4((p+off+.5)/AOGrid.xy,0,0));
            clip(float4(k.b>0&&abs(k.b-z)<=max(.15,z*.01)&&dot(n,DecodeNormal(k.rg))>=.95?1:-1,1,1,1));
        }
    }
    float visibility=lerp(1,saturate(AOAt(pixel,eye,n)),.65);
    clip(float4(1-visibility-.0001,1,1,1));
    return visibility;
#endif
}
float4 WorldAOApply(float3 eye,float alpha,float2 pixel) {
    float visibility=WorldVisibility(eye,alpha,pixel);float2 p=floor(pixel+.5);
    float3 scene=tex2Dlod(WorldScene,float4((p+.5)/AOGrid.xy,0,0)).rgb;
    return float4(scene*visibility,saturate(alpha));
}
float4 WorldFogParams : register(c75);
float4 WorldFogColour : register(c76);
float4 WorldFogProjection : register(c77);
float3 WorldFog(float3 colour,float3 eye){
    if(WorldFogParams.w==0)return colour;
    float z=WorldFogProjection.w>0?abs(eye.z):(WorldFogProjection.x*eye.z+WorldFogProjection.y)/(WorldFogProjection.z*eye.z);
    float f=WorldFogParams.w==3?saturate((WorldFogParams.y-z)/(WorldFogParams.y-WorldFogParams.x)):Fog(z,WorldFogParams);
    return lerp(WorldFogColour.rgb,colour,f);
}
// The fixed-function baseline and AO receiver share one material equation.
// Layer is the independently added texture stage, not occluded diffuse.
float4 WorldFixedShade(float3 eye,float4 base,float4 layer,float visibility) {
    base=saturate(base);
    return float4(WorldFog(saturate(base.rgb*visibility+layer.rgb),eye),saturate(base.a+layer.a));
}
float4 WorldFixedAOApply(float3 eye,float4 colour,float2 pixel) {
    float4 c=saturate(colour);return WorldFixedShade(eye,c,0,WorldVisibility(eye,c.a,pixel));
}
float4 WorldColourBase(float3 eye:TEXCOORD0,float4 colour:COLOR0):COLOR0 {
    return WorldFixedShade(eye,colour,0,1);
}
float4 WorldTextureBase(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0):COLOR0 {
    return WorldFixedShade(eye,colour*tex2D(Base,uv),0,1);
}
float4 WorldTwoStageBase(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0,float2 uv1:TEXCOORD2):COLOR0 {
    return WorldFixedShade(eye,colour*tex2D(Base,uv),tex2D(Layer,uv1),1);
}
float4 WorldColourAO(float3 eye:TEXCOORD0,float4 colour:COLOR0,float2 pixel:VPOS):COLOR0 {
    return WorldAOApply(eye,colour.a,pixel);
}
float4 WorldTextureAO(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0,float2 pixel:VPOS):COLOR0 {
    return WorldAOApply(eye,colour.a*tex2D(Base,uv).a,pixel);
}
float4 WorldTwoStageAO(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0,float2 uv1:TEXCOORD2,float2 pixel:VPOS):COLOR0 {
    return WorldAOApply(eye,saturate(colour.a*tex2D(Base,uv).a+tex2D(Layer,uv1).a),pixel);
}

float4 WorldFixedColourAO(float3 eye:TEXCOORD0,float4 colour:COLOR0,float2 pixel:VPOS):COLOR0 {
    return WorldFixedAOApply(eye,colour,pixel);
}
float4 WorldFixedTextureAO(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0,float2 pixel:VPOS):COLOR0 {
    return WorldFixedAOApply(eye,colour*tex2D(Base,uv),pixel);
}
float4 WorldFixedTwoStageAO(float3 eye:TEXCOORD0,float2 uv:TEXCOORD1,float4 colour:COLOR0,float2 uv1:TEXCOORD2,float2 pixel:VPOS):COLOR0 {
    float4 base=saturate(colour*tex2D(Base,uv)),layer=tex2D(Layer,uv1);
    float alpha=saturate(base.a+layer.a);
    return WorldFixedShade(eye,base,layer,WorldVisibility(eye,alpha,pixel));
}

// Native opaque geometry remains available to the existing batch shader owner.
#include "../native/native_geometry.hlsl"
