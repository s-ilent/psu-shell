// Generated from maintainer assembly. Do not edit generated files.
struct NativeOutput {
  float4 oPos:POSITION0;
  float4 oD0:COLOR0;
  float4 oT0:TEXCOORD0;
};
NativeOutput main(float4 v0:POSITION0, float4 v1:COLOR0, float4 v2:TEXCOORD0) {
  float4 oPos=0;
  float4 oD0=0;
  float4 oT0=0;
  float4 q0=v0.xyzw; oPos.xyzw=q0.xyzw;
  float4 q1=v1.xyzw; oD0.xyzw=q1.xyzw;
  float4 q2=v2.xyzw; oT0.xyzw=q2.xyzw;
  NativeOutput o;
  o.oPos=oPos;
  o.oD0=saturate(oD0);
  o.oT0=oT0;
  return o;
}
