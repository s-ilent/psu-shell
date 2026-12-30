// GTAO: paired slice horizons and analytic projected-normal cosine integral.
// Jimenez et al., Practical Real-Time Strategies for Accurate Indirect Occlusion.
// Hemisphere-aware radius falloff follows the approach described in XeGTAO.
// Capture-only spatial jitter and same-snapshot multi-phase integration.
// Inputs: single-sample RGBA16F oct-normal / positive eye depth.
sampler2D Geometry : register(s0);
sampler2D Visibility : register(s1);
float4 Grid : register(c0); // w,h,1/w,1/h of the evaluation grid
float4 Projection : register(c1); // scale x,y, eye z sign, radius
float4 Params : register(c2); // falloff start fraction, depth filter width, full geometry width,height
float4 Phase : register(c3); // phase index, angular offset, radial offset, reciprocal count
struct VOut { float4 pos:POSITION; float2 uv:TEXCOORD0; };
VOut AOVS(float3 p:POSITION,float2 uv:TEXCOORD0) { VOut o; o.pos=float4(p,1); o.uv=uv; return o; }
float2 centre(float2 pixel) { return (pixel+.5)*Grid.zw; }
float2 sourcePixel(float2 pixel) { return floor((pixel+.5)*(Params.zw/Grid.xy)); }
float2 sourceCentre(float2 pixel) { return (sourcePixel(pixel)+.5)/Params.zw; }
// Exact representative texels, no averaging or change to projection coordinates.
float4 PreparePS(float2 screen:VPOS):COLOR0 {
    return tex2Dlod(Geometry,float4(sourceCentre(floor(screen+.5)),0,0));
}
float4 geometry(float2 pixel) { return tex2Dlod(Geometry,float4(centre(pixel),0,0)); }
bool valid(float d) { return d>0 && d<=65504; }
float3 normal(float2 rg) {
    float2 f=rg*2-1;
    float3 n=float3(f,1-abs(f.x)-abs(f.y));
    n.xy-=float2(n.x>=0?1:-1,n.y>=0?1:-1)*max(-n.z,0);
    return n*rsqrt(max(dot(n,n),1e-10));
}
float3 position(float2 pixel,float d) {
    // D3D9 viewport raster positions are integer pixel centres, not texel UV centres.
    float2 ndc=(sourcePixel(pixel)/Params.zw)*float2(2,-2)+float2(-1,1);
    return float3(ndc*d/Projection.xy,d*Projection.z);
}
bool inside(float2 p) { return all(p>=0)&&all(p<Grid.xy); }
static const float PI=3.14159265358979323846;
float arcCos(float c,float side,float cosN,float sinN) {
    // Algebraically identical integral, with signed sine and angle.
    // No cos(2*h-n) or cos of hemisphere endpoints outside the SM3 range.
    c=clamp(c,-1,1);
    float ss=max(1-c*c,0), s=side*sqrt(ss), h=side*acos(c);
    return .5*(cosN*ss+sinN*(h-s*c));
}
float4 HorizonPS(float2 screen:VPOS):COLOR0 {
    float2 pixel=floor(screen+.5); float4 g=geometry(pixel);
    if(!valid(g.b)) return 1;
    float3 p=position(pixel,g.b), N=normal(g.rg), V=normalize(-p);
    float2 radiusPixels=Projection.w*Projection.xy*Grid.xy*.5/g.b;
    float3 X=normalize(float3(1,0,0)-V*V.x);
    float3 Y=Projection.z*cross(V,X);
    // Fixed-point interleaved gradient noise; use exact power-of-two fractions.
    float seed=frac((pixel.x*275+pixel.y*24)/4096.0)*4096;
    float phase=frac(seed*53/4096.0+Phase.y);
    float radial=frac((frac(((pixel.x+17)*24-(pixel.y+31)*275)/4096.0)*4096)*53/4096.0+Phase.z);
    float total=0, nv=dot(N,V);
    [loop] for(int k=0;k<4;k++) {
        float phi=(k+phase)*(PI/4);
        float3 T=X*cos(phi)+Y*sin(phi);
        // Uniform angular slices about the view ray, projected into the image.
        float3 D=T-V*(T.z/V.z);
        float2 dir=normalize(float2(D.x,-D.y));
        // Project N onto the slice plane (V,T).
        float nt=dot(N,T);
        float lenN=sqrt(nv*nv+nt*nt);
        if(lenN>1e-5) {
            float cosN=clamp(nv/lenN,-1,1), sinN=clamp(nt/lenN,-1,1);
            // cos(n +/- pi/2) = -/+sin(n). For back-facing
            // normals the visible hemisphere wraps across the +/-pi seam.
            float2 low=cosN>=0?float2(-sinN,sinN):float2(-1,-1);
            float2 high=cosN>=0?float2(1,1):float2(sinN,-sinN);
            float2 horizons=low;
            float jitter=frac(radial+k*.25);
            [loop] for(int i=1;i<=6;i++) {
                float t=(i-1+jitter)/6.0;
                float2 offset=round(radiusPixels*dir*max(t,.001));
                [unroll] for(int side=0;side<2;side++) {
                    float2 q=pixel+(side==0?offset:-offset);
                    if(inside(q)&&any(q!=pixel)) {
                        float d=geometry(q).b;
                        if(valid(d)) {
                            float3 delta=position(q,d)-p;
                            float dist=length(delta);
                            if(dist>1e-6 && dist<Projection.w) {
                                float w=saturate((1-dist/Projection.w)/(1-Params.x));
                                float c=clamp(dot(V,delta)/dist,-1,1);
                                horizons[side]=max(horizons[side],lerp(low[side],c,w));
                            }
                        }
                    }
                }
            }
            float2 hc=clamp(horizons,low,high);
            float integral=arcCos(hc.x,1,cosN,sinN)-arcCos(high.x,1,cosN,sinN)
                         +arcCos(hc.y,-1,cosN,sinN)-arcCos(high.y,-1,cosN,sinN);
            total+=lenN*max(integral,0);
        }
    }
    float v=saturate(total/4);
    if(Phase.x>0) v=lerp(tex2Dlod(Visibility,float4(centre(pixel),0,0)).r,v,Phase.w);
    return float4(v,v,v,1);
}
float FilterVisibility(float2 pixel,float4 g) {
    if(!valid(g.b)) return 1;
    float3 n=normal(g.rg); float sum=0,weights=0;
    [unroll] for(int y=-1;y<=1;y++) [unroll] for(int x=-1;x<=1;x++) {
        float2 q=pixel+float2(x,y);
        if(inside(q)) {
            float4 s=geometry(q);
            if(valid(s.b)) {
                float w=exp2(-abs(s.b-g.b)/Params.y)*pow(saturate(dot(n,normal(s.rg))),8);
                w*= (x==0?2:1)*(y==0?2:1);
                sum+=tex2Dlod(Visibility,float4(centre(q),0,0)).r*w; weights+=w;
            }
        }
    }
    return weights>1e-6?sum/weights:1;
}
float4 FilterPS(float2 screen:VPOS):COLOR0 {
    float2 pixel=floor(screen+.5);float v=FilterVisibility(pixel,geometry(pixel));
    return float4(v,v,v,1);
}
// Live receivers need the same representative depth/normal as well as AO.
// Store the original 8-bit visibility code as an exactly representable half
// integer; no second texture fetch or half-normalized visibility error.
float4 FilterPackedPS(float2 screen:VPOS):COLOR0 {
    float2 pixel=floor(screen+.5);float4 g=geometry(pixel);
    return float4(g.rgb,floor(saturate(FilterVisibility(pixel,g))*255+.5));
}
