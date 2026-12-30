// Generated from maintainer assembly. Do not edit generated files.
float4 c0:register(c0);
float4 c1:register(c1);
float4 c2:register(c2);
float4 c3:register(c3);
float4 c4:register(c4);
float4 c5:register(c5);
float4 c6:register(c6);
float4 c7:register(c7);
float4 c12:register(c12);
float4 c13:register(c13);
float4 c14:register(c14);
float4 c15:register(c15);
struct NativeOutput {
  float4 oPos:POSITION0;
  float4 oT0:TEXCOORD0;
  float4 oT1:TEXCOORD1;
  float4 oD0:COLOR0;
  float4 oD1:COLOR1;
};
NativeOutput main(float4 v0:POSITION0, float4 v1:COLOR0, float4 v2:COLOR1) {
  float4 oPos=0;
  float4 oT0=0;
  float4 oT1=0;
  float4 oD0=0;
  float4 oD1=0;
  float4 q0=dot((v0.xyzw).xyzw,(c12.xyzw).xyzw); oPos.x=q0.x;
  float4 q1=dot((v0.xyzw).xyzw,(c13.xyzw).xyzw); oPos.y=q1.y;
  float4 q2=dot((v0.xyzw).xyzw,(c14.xyzw).xyzw); oPos.z=q2.z;
  float4 q3=dot((v0.xyzw).xyzw,(c15.xyzw).xyzw); oPos.w=q3.w;
  float4 q4=dot((v0.xyzw).xyzw,(c0.xyzw).xyzw); oT0.x=q4.x;
  float4 q5=dot((v0.xyzw).xyzw,(c1.xyzw).xyzw); oT0.y=q5.y;
  float4 q6=dot((v0.xyzw).xyzw,(c2.xyzw).xyzw); oT0.z=q6.z;
  float4 q7=dot((v0.xyzw).xyzw,(c3.xyzw).xyzw); oT0.w=q7.w;
  float4 q8=dot((v0.xyzw).xyzw,(c4.xyzw).xyzw); oT1.x=q8.x;
  float4 q9=dot((v0.xyzw).xyzw,(c5.xyzw).xyzw); oT1.y=q9.y;
  float4 q10=dot((v0.xyzw).xyzw,(c6.xyzw).xyzw); oT1.z=q10.z;
  float4 q11=dot((v0.xyzw).xyzw,(c7.xyzw).xyzw); oT1.w=q11.w;
  float4 q12=v1.xyzw; oD0.xyzw=q12.xyzw;
  float4 q13=v2.xyzw; oD1.xyzw=q13.xyzw;
  NativeOutput o;
  o.oPos=oPos;
  o.oT0=oT0;
  o.oT1=oT1;
  o.oD0=saturate(oD0);
  o.oD1=saturate(oD1);
  return o;
}
