// Generated from maintainer assembly. Do not edit generated files.
float4 c12:register(c12);
float4 c13:register(c13);
float4 c14:register(c14);
float4 c15:register(c15);
static const float4 c0=float4(0.00000000e+00,0.00000000e+00,0.00000000e+00,0.00000000e+00);
struct NativeOutput {
  float4 oPos:POSITION0;
  float4 oT1:TEXCOORD1;
  float4 oD0:COLOR0;
  float4 oT0:TEXCOORD0;
};
NativeOutput main(float4 v0:POSITION0) {
  float4 r0=0;
  float4 oPos=0;
  float4 oT1=0;
  float4 oD0=0;
  float4 oT0=0;
  float4 q0=dot((v0.xyzw).xyzw,(c12.xyzw).xyzw); r0.x=q0.x;
  float4 q1=dot((v0.xyzw).xyzw,(c13.xyzw).xyzw); r0.y=q1.y;
  float4 q2=dot((v0.xyzw).xyzw,(c14.xyzw).xyzw); r0.z=q2.z;
  float4 q3=dot((v0.xyzw).xyzw,(c15.xyzw).xyzw); r0.w=q3.w;
  float4 q4=r0.xyzw; oPos.xyzw=q4.xyzw;
  float4 q5=r0.xyzw; oT1.xyzw=q5.xyzw;
  float4 q6=c0.xxxx; oD0.xyzw=q6.xyzw;
  float4 q7=c0.xxxx; oT0.xyzw=q7.xyzw;
  NativeOutput o;
  o.oPos=oPos;
  o.oT1=oT1;
  o.oD0=saturate(oD0);
  o.oT0=oT0;
  return o;
}
