float3 NativeFace(float3 eye){float3 n=unit(cross(ddx(eye),ddy(eye)));return dot(n,eye)>0?-n:n;}
float4 NativeGeometry(float3 eye,float alpha){float3 n=NativeFace(eye);float2 oct=n.xy/max(abs(n.x)+abs(n.y)+abs(n.z),1e-20);if(n.z<0)oct=(1-abs(oct.yx))*float2(oct.x>=0?1:-1,oct.y>=0?1:-1);return float4(oct*.5+.5,abs(eye.z),saturate(alpha));}
float4 NativeOpaqueGeometryPS(float3 eye:TEXCOORD4):COLOR0{return NativeGeometry(eye,1);}
