// Generated from maintainer assembly. Do not edit generated files.
float4 main(float4 t1:TEXCOORD1):COLOR0 {
  float4 r0=0;
  float4 oC0=0;
  float4 q0=1.0/(t1.wwww).x; r0.w=q0.w;
  float4 q1=r0.wwww*t1.zzzz; r0.xyzw=q1.xyzw;
  float4 q2=r0.xyzw; oC0.xyzw=q2.xyzw;
  return oC0;
}
