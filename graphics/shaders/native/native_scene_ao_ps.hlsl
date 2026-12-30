// Native programmable geometry and ambient visibility, using the neutral scene library.
#include "native_scene_material.hlsl"
#include "../materials/ao_lookup.hlsl"
#include "native_geometry.hlsl"

float NativeVisibilityForNormal(float3 eye,float alpha,float2 pixel,float3 n){
#if defined(PSU_FORWARD_AO)
    return saturate(ForwardVisibility(eye,n,pixel));
#else
    float z=abs(eye.z);
    float4 g=tex2Dlod(FullGeometry,float4((floor(pixel+.5)+.5)/AOGrid.xy,0,0));
    // Both rejection policies are unchanged. Define every TEXKILL lane:
    // Wine's SM3 compiler/translator can discard on stale scalar-clip lanes.
    clip(float4(g.b>0&&abs(g.b-z)<=max(.05,z*.0015)&&dot(n,DecodeNormal(g.rg))>=.95?1:-1,
                AOPolicy.x>0?alpha-.999999:1,1,1));
    return saturate(AOAt(pixel,eye,n));
#endif
}
float NativeAmbientVisibility(float3 eye,float alpha,float2 pixel)
{
    return NativeVisibilityForNormal(eye,alpha,pixel,NativeFace(eye));
}
// Geometry evaluates only alpha-producing inputs. Do not sample shadow or RGB-only layers.
float4 NativeNGeometry(float4 colour:COLOR0,float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,colour.a);}
float4 NativeT1NGeometry(float4 colour:COLOR0,float4 uv:TEXCOORD0,float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,colour.a*tex2D(SceneBase,uv.xy).a);}
float4 BakedC1T0Geometry(float4 c:COLOR0,float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,c.a);}
float4 BakedC2T0Geometry(float4 c:COLOR0,float4 d:COLOR1,float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,c.a*d.a);}
float4 BakedT1Geometry(float4 c:COLOR0,float4 uv:TEXCOORD0,float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,c.a*tex2D(SceneBase,uv.xy).a);}
float4 BakedCallbackGeometry(float4 c:COLOR0,float4 uv1:TEXCOORD1,float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,c.a*tex2D(SceneBase,uv1.xy).a);}

float4 NativeNAO(float4 colour:COLOR0,float4 receiver:TEXCOORD0,float4 shadow:TEXCOORD1,float3 eye:TEXCOORD4,float3 noAmbient:TEXCOORD5,float2 pixel:VPOS):COLOR0{
    float vis=NativeAmbientVisibility(eye,colour.a,pixel);
    return SceneNPS(float4(lerp(noAmbient,colour.rgb,vis),colour.a),receiver,shadow);
}
float4 NativeT1NAO(float4 colour:COLOR0,float4 uv:TEXCOORD0,float4 receiver:TEXCOORD1,float4 shadow:TEXCOORD2,float3 eye:TEXCOORD4,float3 noAmbient:TEXCOORD5,float2 pixel:VPOS):COLOR0{
    float4 tex=tex2D(SceneBase,uv.xy);float alpha=colour.a*tex.a;
    float vis=NativeAmbientVisibility(eye,alpha,pixel);
    float4 lit=float4(lerp(noAmbient,colour.rgb,vis)*tex.rgb,alpha);
    return SceneSubtract(lit,SceneShadowTaps(shadow),receiver);
}
float4 BakedShade(SceneMaterial m,float4 receiver,float4 shadow,float3 eye,float2 pixel,bool strict){
    float visibility=lerp(1,NativeAmbientVisibility(eye,m.diffuse.a,pixel),.65);
    return SceneShade(m,SceneShadowTaps(shadow),receiver,strict,visibility);
}
float4 BakedC1T0AO(float4 c:COLOR0,float4 r:TEXCOORD0,float4 s:TEXCOORD1,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{return BakedShade(SceneDiffuse(c),r,s,eye,p,false);}
float4 BakedC2T0AO(float4 c:COLOR0,float4 d:COLOR1,float4 r:TEXCOORD0,float4 s:TEXCOORD1,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{return BakedShade(SceneDiffuse(c*d),r,s,eye,p,false);}
float4 BakedT1AO(float4 c:COLOR0,float4 uv:TEXCOORD0,float4 r:TEXCOORD1,float4 s:TEXCOORD2,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{return BakedShade(SceneDiffuse(c*tex2D(SceneBase,uv.xy)),r,s,eye,p,false);}
float4 BakedT1StrictAO(float4 c:COLOR0,float4 uv:TEXCOORD0,float4 r:TEXCOORD1,float4 s:TEXCOORD2,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{return BakedShade(SceneDiffuse(c*tex2D(SceneBase,uv.xy)),r,s,eye,p,true);}
float4 BakedInvertedAO(float4 c:COLOR0,float4 d:COLOR1,float4 uv:TEXCOORD0,float4 uv1:TEXCOORD1,float4 r:TEXCOORD2,float4 s:TEXCOORD3,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{
    float4 base=tex2D(SceneBase,uv.xy),layer=tex2D(SceneLayer,uv1.xy);
    return BakedShade(SceneInverted(c,d.a,base,layer),r,s,eye,p,false);
}
float4 BakedTerrainAO(float4 c:COLOR0,float4 uv:TEXCOORD0,float4 uv1:TEXCOORD1,float4 r:TEXCOORD2,float4 s:TEXCOORD3,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{
    float4 base=tex2D(SceneBase,uv.xy),layer=tex2D(SceneLayer,uv1.xy);
    return BakedShade(SceneTerrain(c,base,layer),r,s,eye,p,false);
}
float4 BakedCallbackAO(float4 c:COLOR0,float4 uv:TEXCOORD0,float4 uv1:TEXCOORD1,float4 r:TEXCOORD2,float4 s:TEXCOORD3,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{
    float a=tex2D(SceneBase,uv1.xy).a;
    return BakedShade(SceneCallback(c,tex2D(SceneBase,uv.xy),a),r,s,eye,p,false);
}
float4 BakedCallbackDesertAO(float4 c:COLOR0,float4 uv:TEXCOORD0,float4 uv1:TEXCOORD1,float4 r:TEXCOORD2,float4 s:TEXCOORD3,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{
    float a=tex2D(SceneBase,uv1.xy).a;
    return BakedShade(SceneDesertCallback(c,tex2D(SceneBase,uv.xy),tex2D(SceneLayer,uv1.xy),a),r,s,eye,p,false);
}

#if defined(PSU_NATIVE_TABLE_FOG)
// Reconstruct the same clip Z/W from the admitted canonical projection.
float4 NativeAOTableFog(float4 colour, float3 eye)
{
    float2 fogClip = float2(SceneFogProjection.x * eye.z + SceneFogProjection.y,
                            SceneFogProjection.z * eye.z);
    return SceneTableFog(colour, fogClip);
}
float4 NativeNAOFog(float4 colour : COLOR0, float4 receiver : TEXCOORD0, float4 shadow : TEXCOORD1, float3 eye : TEXCOORD4, float3 noAmbient : TEXCOORD5, float2 pixel : VPOS) : COLOR0
{
    return NativeAOTableFog(NativeNAO(colour, receiver, shadow, eye, noAmbient, pixel), eye);
}
float4 NativeT1NAOFog(float4 colour : COLOR0, float4 uv : TEXCOORD0, float4 receiver : TEXCOORD1, float4 shadow : TEXCOORD2, float3 eye : TEXCOORD4, float3 noAmbient : TEXCOORD5, float2 pixel : VPOS) : COLOR0
{
    return NativeAOTableFog(NativeT1NAO(colour, uv, receiver, shadow, eye, noAmbient, pixel), eye);
}
float4 BakedC1T0AOFog(float4 c : COLOR0, float4 r : TEXCOORD0, float4 s : TEXCOORD1, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedC1T0AO(c, r, s, eye, p), eye);
}
float4 BakedC2T0AOFog(float4 c : COLOR0, float4 d : COLOR1, float4 r : TEXCOORD0, float4 s : TEXCOORD1, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedC2T0AO(c, d, r, s, eye, p), eye);
}
float4 BakedT1AOFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedT1AO(c, uv, r, s, eye, p), eye);
}
float4 BakedT1StrictAOFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 r : TEXCOORD1, float4 s : TEXCOORD2, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedT1StrictAO(c, uv, r, s, eye, p), eye);
}
float4 BakedInvertedAOFog(float4 c : COLOR0, float4 d : COLOR1, float4 uv : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedInvertedAO(c, d, uv, uv1, r, s, eye, p), eye);
}
float4 BakedTerrainAOFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedTerrainAO(c, uv, uv1, r, s, eye, p), eye);
}
float4 BakedCallbackAOFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedCallbackAO(c, uv, uv1, r, s, eye, p), eye);
}
float4 BakedCallbackDesertAOFog(float4 c : COLOR0, float4 uv : TEXCOORD0, float4 uv1 : TEXCOORD1, float4 r : TEXCOORD2, float4 s : TEXCOORD3, float3 eye : TEXCOORD4, float2 p : VPOS) : COLOR0
{
    return NativeAOTableFog(BakedCallbackDesertAO(c, uv, uv1, r, s, eye, p), eye);
}
#endif

#if defined(PSU_NATIVE_PIXEL_LIGHT)
float3 NativeSmoothEyeNormal(float3 eye,float3 normal)
{
    float len2=dot(normal,normal);
    if (!(len2>1e-20)) return NativeFace(eye);
    float3 n=normal*rsqrt(len2);
    return dot(n,eye)>0?-n:n;
}
float4 NativeSmoothGeometry(float3 eye,float3 normal,float alpha)
{
    float3 n=NativeSmoothEyeNormal(eye,normal);
    float2 oct=n.xy/max(abs(n.x)+abs(n.y)+abs(n.z),1e-20);
    if(n.z<0)oct=(1-abs(oct.yx))*float2(oct.x>=0?1:-1,oct.y>=0?1:-1);
    return float4(oct*.5+.5,abs(eye.z),saturate(alpha));
}
float4 NativeNGeometryPixel(float4 c:COLOR0,float3 eye:TEXCOORD4,float3 normal:TEXCOORD7):COLOR0
{
    return NativeSmoothGeometry(eye,normal,c.a);
}
float4 NativeT1NGeometryPixel(float4 c:COLOR0,float4 uv:TEXCOORD0,float3 eye:TEXCOORD4,float3 normal:TEXCOORD7):COLOR0
{
    return NativeSmoothGeometry(eye,normal,c.a*tex2D(SceneBase,uv.xy).a);
}
float4 NativeNAOPixel(float4 colour:COLOR0,float4 r:TEXCOORD0,float4 s:TEXCOORD1,float3 eye:TEXCOORD4,float3 n:TEXCOORD5,float3 normal:TEXCOORD7,float2 p:VPOS):COLOR0
{
    float vis=NativeVisibilityForNormal(eye,colour.a,p,NativeSmoothEyeNormal(eye,normal));
    float4 result=SceneNPS(ScenePixelLight(n,colour.a,vis),r,s);
#ifdef PSU_NATIVE_TABLE_FOG
    result=NativeAOTableFog(result,eye);
#endif
    return result;
}
float4 NativeT1NAOPixel(float4 colour:COLOR0,float4 uv:TEXCOORD0,float4 r:TEXCOORD1,float4 s:TEXCOORD2,float3 eye:TEXCOORD4,float3 n:TEXCOORD5,float3 normal:TEXCOORD7,float2 p:VPOS):COLOR0
{
    float4 base=tex2D(SceneBase,uv.xy);
    float vis=NativeVisibilityForNormal(eye,colour.a*base.a,p,NativeSmoothEyeNormal(eye,normal));
    float4 result=SceneSubtract(ScenePixelLight(n,colour.a,vis)*base,SceneShadowTaps(s),r);
#ifdef PSU_NATIVE_TABLE_FOG
    result=NativeAOTableFog(result,eye);
#endif
    return result;
}
#endif
