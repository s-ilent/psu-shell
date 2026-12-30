float3 unit(float3 v) {return v*rsqrt(max(dot(v,v),1e-20));}
// Diagnostic replay only: s4 is half-resolution AO, s5 is full geometry.
// Four depth/normal-aware taps; no ambient visibility across silhouettes.
sampler2D AmbientVisibility : register(s4);
sampler2D FullGeometry : register(s5);
float4 AOGrid : register(c60); // full w,h; AO w,h
float3 DecodeNormal(float2 rg) {
    float2 f=rg*2-1; float3 n=float3(f,1-abs(f.x)-abs(f.y));
    n.xy-=float2(n.x>=0?1:-1,n.y>=0?1:-1)*max(-n.z,0); return unit(n);
}
float4 AOPolicy : register(c61); // alpha gate, scene edge gate, packed live AO, unused
float AOAt(float2 pixel,float3 eye,float3 n) {
    // Locate the actual full-resolution representative texels, not nominal AO UV centres.
    pixel=floor(pixel+.5);
    float2 ratio=AOGrid.xy/AOGrid.zw;
    float2 b=floor((pixel+.5)/ratio-.5);
    float2 a=floor((b+.5)*ratio), z=floor((b+1.5)*ratio);
    b+=float2(pixel.x<a.x?-1:(pixel.x>z.x?1:0),pixel.y<a.y?-1:(pixel.y>z.y?1:0));
    a=floor((b+.5)*ratio);z=floor((b+1.5)*ratio);
    float2 f=saturate((pixel-a)/max(z-a,1)); float sum=0,ws=0;
    [unroll] for(int y=0;y<=1;y++) [unroll] for(int x=0;x<=1;x++) {
        float2 k=b+float2(x,y);
        if(all(k>=0)&&all(k<AOGrid.zw)) {
            float2 uv=(k+.5)/AOGrid.zw;
            float4 g;float v;
            [branch] if(AOPolicy.z>0) {
                g=tex2Dlod(AmbientVisibility,float4(uv,0,0));v=g.a/255;
            } else {
                float2 guv=(floor((k+.5)*AOGrid.xy/AOGrid.zw)+.5)/AOGrid.xy;
                g=tex2Dlod(FullGeometry,float4(guv,0,0));
                v=tex2Dlod(AmbientVisibility,float4(uv,0,0)).r;
            }
            float w=(x?f.x:1-f.x)*(y?f.y:1-f.y);
            w*=g.b>0?exp2(-abs(g.b-abs(eye.z))/.8)*pow(saturate(dot(n,DecodeNormal(g.rg))),8):0;
            sum+=w*v;ws+=w;
        }
    }
    return ws>1e-5?saturate(sum/ws):1;
}

#if defined(PSU_FORWARD_AO)
bool ForwardGeometryMatches(float storedDepth,float eyeDepth,float normalDot) {
    return eyeDepth>0 && eyeDepth<=65504 && storedDepth>0 && storedDepth<=65504 &&
           abs(storedDepth-eyeDepth)<=max(.05f,eyeDepth*.0015f) && normalDot>=.95f;
}
float ForwardVisibility(float3 eye,float3 n,float2 pixel) {
    [branch] if(!(AOPolicy.w>0) || !all(AOGrid>0))return 1;
    float2 p=floor(pixel+.5);
    [branch] if(!all(p>=0) || !all(p<AOGrid.xy))return 1;
    float4 g=tex2Dlod(FullGeometry,float4((p+.5)/AOGrid.xy,0,0));
    [branch] if(!ForwardGeometryMatches(g.b,abs(eye.z),dot(n,DecodeNormal(g.rg))))return 1;
    return AOAt(pixel,eye,n);
}
#endif
