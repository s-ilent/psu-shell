// Generated from maintainer assembly. Do not edit generated files.
static const float4 c0=float4(-5.00000000e-01,3.33333343e-01,6.66666687e-01,2.50000000e-01);
sampler2D s0:register(s0);
sampler2D s1:register(s1);
float4 main(float4 t0:TEXCOORD0):COLOR0 {
  float4 r0=0;
  float4 r1=0;
  float4 r2=0;
  float4 r3=0;
  float4 oC0=0;
  float4 q0=tex2D(s0,(t0.xyzw).xy); r0.xyzw=q0.xyzw;
  float4 q1=r0.xyzw+c0.xxxx; r0.xy=q1.xy;
  float4 q2=r0.xyzw*c0.yyyy+t0.xyzw; r1.xy=q2.xy;
  float4 q3=r0.xyzw*c0.zzzz+t0.xyzw; r2.xy=q3.xy;
  float4 q4=r0.xyzw+t0.xyzw; r0.xy=q4.xy;
  float4 q5=tex2D(s1,(t0.xyzw).xy); r3.xyzw=q5.xyzw;
  float4 q6=tex2D(s1,(r1.xyzw).xy); r1.xyzw=q6.xyzw;
  float4 q7=tex2D(s1,(r2.xyzw).xy); r2.xyzw=q7.xyzw;
  float4 q8=tex2D(s1,(r0.xyzw).xy); r0.xyzw=q8.xyzw;
  float4 q9=r3.xyzw+r1.xyzw; r1.xyzw=q9.xyzw;
  float4 q10=r2.xyzw+r1.xyzw; r1.xyzw=q10.xyzw;
  float4 q11=r0.xyzw+r1.xyzw; r0.xyzw=q11.xyzw;
  float4 q12=r0.xyzw*c0.wwww; r0.xyzw=q12.xyzw;
  float4 q13=r0.xyzw; oC0.xyzw=q13.xyzw;
  return oC0;
}
