// Generated from maintainer assembly. Do not edit generated files.
static const float4 c0=float4(-5.00000000e-01,1.11111112e-01,2.22222224e-01,3.33333343e-01);
static const float4 c1=float4(4.44444448e-01,2.00000003e-01,0.00000000e+00,0.00000000e+00);
sampler2D s0:register(s0);
sampler2D s1:register(s1);
float4 main(float4 t0:TEXCOORD0):COLOR0 {
  float4 r0=0;
  float4 r1=0;
  float4 r2=0;
  float4 r3=0;
  float4 r4=0;
  float4 oC0=0;
  float4 q0=tex2D(s1,(t0.xyzw).xy); r0.xyzw=q0.xyzw;
  float4 q1=r0.xyzw+c0.xxxx; r0.xy=q1.xy;
  float4 q2=r0.xyzw*c0.yyyy+t0.xyzw; r1.xy=q2.xy;
  float4 q3=r0.xyzw*c0.zzzz+t0.xyzw; r2.xy=q3.xy;
  float4 q4=r0.xyzw*c0.wwww+t0.xyzw; r3.xy=q4.xy;
  float4 q5=r0.xyzw*c1.xxxx+t0.xyzw; r0.xy=q5.xy;
  float4 q6=tex2D(s0,(t0.xyzw).xy); r4.xyzw=q6.xyzw;
  float4 q7=tex2D(s0,(r1.xyzw).xy); r1.xyzw=q7.xyzw;
  float4 q8=tex2D(s0,(r2.xyzw).xy); r2.xyzw=q8.xyzw;
  float4 q9=tex2D(s0,(r3.xyzw).xy); r3.xyzw=q9.xyzw;
  float4 q10=tex2D(s0,(r0.xyzw).xy); r0.xyzw=q10.xyzw;
  float4 q11=r4.xyzw+r1.xyzw; r1.xyzw=q11.xyzw;
  float4 q12=r2.xyzw+r1.xyzw; r1.xyzw=q12.xyzw;
  float4 q13=r3.xyzw+r1.xyzw; r1.xyzw=q13.xyzw;
  float4 q14=r0.xyzw+r1.xyzw; r0.xyzw=q14.xyzw;
  float4 q15=r0.xyzw*c1.yyyy; r0.xyzw=q15.xyzw;
  float4 q16=r0.xyzw; oC0.xyzw=q16.xyzw;
  return oC0;
}
