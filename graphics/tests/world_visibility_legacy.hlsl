float3 WorldFaceNormal(float3 eye) {
    float3 n=unit(cross(ddx(eye),ddy(eye)));
    return dot(n,eye)>0?-n:n;
}
float WorldVisibility(float3 eye,float alpha,float2 pixel) {
    float3 n=WorldFaceNormal(eye);float z=abs(eye.z);
    float2 p=floor(pixel+.5);
    float4 g=tex2Dlod(FullGeometry,float4((p+.5)/AOGrid.xy,0,0));
    clip(g.b>0 && abs(g.b-z)<=max(.05,z*.0015) && dot(n,DecodeNormal(g.rg))>=.95 ? 1:-1);
    if(AOPolicy.x>0)clip(alpha-0.999999);
    // A resolved MSAA source cannot recover individual covered samples.
    // Exclude depth/normal discontinuities rather than replacing silhouettes.
    if(AOPolicy.y>0) {
        clip(all(p>=1)&&all(p<AOGrid.xy-1)?1:-1);
        [unroll] for(int i=0;i<4;i++){
            float2 off=i==0?float2(-1,0):i==1?float2(1,0):i==2?float2(0,-1):float2(0,1);
            float4 k=tex2Dlod(FullGeometry,float4((p+off+.5)/AOGrid.xy,0,0));
            clip(k.b>0&&abs(k.b-z)<=max(.15,z*.01)&&dot(n,DecodeNormal(k.rg))>=.95?1:-1);
        }
    }
    float visibility=lerp(1,saturate(AOAt(pixel,eye,n)),.65);
    clip(1-visibility-.0001);
    return visibility;
}
