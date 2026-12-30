#pragma once
// One on-demand shader pair; borrowed renderer textures are never cached here.
#include <d3dcompiler.h>
#include <cstring>
static IDirect3DVertexShader9* preview_vs;
static IDirect3DPixelShader9* preview_ps;
static bool preview_failed,preview_draw_failed,preview_restore_fault,preview_restore_failed_frame;
static constexpr char preview_hlsl[] = R"PSU(
sampler2D Input : register(s0);
float4 Params : register(c0); // view, gain/depth range
struct V { float4 pos:POSITION; float2 uv:TEXCOORD0; };
V PreviewVS(float3 p:POSITION,float2 uv:TEXCOORD0) { V o;o.pos=float4(p,1);o.uv=uv;return o; }
float4 PreviewPS(float2 uv:TEXCOORD0):COLOR0 {
    float4 t=tex2D(Input,uv); float3 rgb=t.rgb*Params.y;
    if(Params.x==1) rgb=t.a.xxx*Params.y;
    else if(Params.x==2) {
        float2 f=t.rg*2-1;
        float3 n=float3(f,1-abs(f.x)-abs(f.y));
        n.xy-=float2(n.x>=0?1:-1,n.y>=0?1:-1)*max(-n.z,0);
        rgb=(normalize(n)*.5+.5)*(t.b>0 && t.b<=65504);
    } else if(Params.x==3) rgb=(t.b>0 && t.b<=65504)?saturate(log2(1+t.b)/log2(1+Params.y)).xxx:0;
    else if(Params.x==4) rgb=t.r.xxx;
    else if(Params.x==5) rgb=t.rgb*t.a*Params.y;
    return float4(saturate(rgb),1);
}
)PSU";
static void preview_release() {
    if(preview_vs) preview_vs->Release();
    if(preview_ps) preview_ps->Release();
    preview_vs=nullptr; preview_ps=nullptr; preview_failed=preview_draw_failed=preview_restore_fault=preview_restore_failed_frame=false;
}
static bool preview_prepare() {
    if(preview_vs && preview_ps) return true;
    if(preview_failed || !owner) return false;
    wchar_t path[MAX_PATH+32]{};
    UINT n=GetSystemDirectoryW(path,MAX_PATH);
    HMODULE lib=nullptr;
    if(n && n<MAX_PATH) {
        const wchar_t suffix[]=L"\\d3dcompiler_47.dll";
        for(unsigned i=0;i<sizeof(suffix)/sizeof(*suffix);++i) path[n+i]=suffix[i];
        lib=LoadLibraryW(path);
        if(!lib){const wchar_t fallback[]=L"\\d3dcompiler_43.dll";for(unsigned i=0;i<sizeof(fallback)/sizeof(*fallback);++i) path[n+i]=fallback[i];lib=LoadLibraryW(path);}
    }
    auto compile=lib?reinterpret_cast<decltype(&D3DCompile)>(GetProcAddress(lib,"D3DCompile")):nullptr;
    ID3DBlob* code=nullptr;
    bool ok=compile && SUCCEEDED(compile(preview_hlsl,sizeof(preview_hlsl)-1,"PSU preview",nullptr,nullptr,"PreviewVS","vs_3_0",0,0,&code,nullptr)) && code;
    if(ok) ok=SUCCEEDED(owner->CreateVertexShader(static_cast<const DWORD*>(code->GetBufferPointer()),&preview_vs));
    if(code){code->Release();code=nullptr;}
    if(ok) ok=SUCCEEDED(compile(preview_hlsl,sizeof(preview_hlsl)-1,"PSU preview",nullptr,nullptr,"PreviewPS","ps_3_0",0,0,&code,nullptr)) && code;
    if(ok) ok=SUCCEEDED(owner->CreatePixelShader(static_cast<const DWORD*>(code->GetBufferPointer()),&preview_ps));
    if(code) code->Release();
    if(lib) FreeLibrary(lib);
    if(!ok){preview_release();preview_failed=true;}
    return ok;
}
struct PreviewDraw { IDirect3DTexture9* texture; ImVec2 lo,hi; unsigned mode; float gain; };
static void preview_draw(const ImDrawList*,const ImDrawCmd* cmd) {
    PreviewDraw p{};std::memcpy(&p,cmd->UserCallbackData,sizeof(p));
    preview_draw_failed=true;
    if(preview_restore_fault||!owner||!preview_vs||!preview_ps||!p.texture)return;
    IDirect3DSurface9* surface=nullptr; IDirect3DSurface9* rt=nullptr;
    bool safe=SUCCEEDED(p.texture->GetSurfaceLevel(0,&surface)) && SUCCEEDED(owner->GetRenderTarget(0,&rt)) && surface!=rt;
    for(unsigned i=1;i<4 && safe;i++) {
        IDirect3DSurface9* other=nullptr;
        if(SUCCEEDED(owner->GetRenderTarget(i,&other)) && other==surface) safe=false;
        if(other)other->Release();
    }
    if(surface)surface->Release();if(rt)rt->Release();if(!safe)return;
    D3DVIEWPORT9 vp{}; IDirect3DStateBlock9* block=nullptr;
    IDirect3DVertexBuffer9* stream=nullptr; UINT offset=0,stride=0;
    if(FAILED(owner->GetViewport(&vp)) || !vp.Width || !vp.Height || FAILED(owner->GetStreamSource(0,&stream,&offset,&stride)))return;
    if(FAILED(owner->CreateStateBlock(D3DSBT_ALL,&block)) || !block || FAILED(block->Capture())) {
        if(block)block->Release();if(stream)stream->Release();return;
    }
    RECT clip{LONG(cmd->ClipRect.x),LONG(cmd->ClipRect.y),LONG(cmd->ClipRect.z),LONG(cmd->ClipRect.w)};
    struct Vertex { float x,y,z,u,v; } q[4];
    for(unsigned i=0;i<4;i++) {
        float x=i&1?p.hi.x:p.lo.x,y=i&2?p.hi.y:p.lo.y;
        q[i]={2*(x-float(vp.X)-.5f)/float(vp.Width)-1,1-2*(y-float(vp.Y)-.5f)/float(vp.Height),0.5f,float(i&1),float((i>>1)&1)};
    }
    float c[4]={float(p.mode),p.gain,0,0};
    bool ok=SUCCEEDED(owner->SetScissorRect(&clip)) && SUCCEEDED(owner->SetRenderState(D3DRS_SCISSORTESTENABLE,TRUE)) &&
        SUCCEEDED(owner->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE)) && SUCCEEDED(owner->SetRenderState(D3DRS_COLORWRITEENABLE,15)) &&
        SUCCEEDED(owner->SetRenderState(D3DRS_SRGBWRITEENABLE,FALSE)) && SUCCEEDED(owner->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0)) &&
        SUCCEEDED(owner->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT)) && SUCCEEDED(owner->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT)) &&
        SUCCEEDED(owner->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE)) && SUCCEEDED(owner->SetFVF(D3DFVF_XYZ|D3DFVF_TEX1)) &&
        SUCCEEDED(owner->SetVertexShader(preview_vs)) && SUCCEEDED(owner->SetPixelShader(preview_ps)) &&
        SUCCEEDED(owner->SetPixelShaderConstantF(0,c,1)) && SUCCEEDED(owner->SetTexture(0,p.texture));
    if(ok)ok=SUCCEEDED(owner->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(Vertex)));
    // Unbind the borrowed texture even if restoring the state block fails.
    owner->SetTexture(0,nullptr);
    bool restored=SUCCEEDED(block->Apply());
    if(!restored)restored=SUCCEEDED(block->Apply());
    bool stream_restored=SUCCEEDED(owner->SetStreamSource(0,stream,offset,stride));
    if(!stream_restored)stream_restored=SUCCEEDED(owner->SetStreamSource(0,stream,offset,stride));
    restored=restored&&stream_restored;
    if(!restored)preview_restore_fault=preview_restore_failed_frame=true;
    preview_draw_failed=!(ok && restored);
    if(stream)stream->Release();block->Release();
}
static bool preview_buffer(const PsuGraphicsBuffer& b,unsigned mode,float gain,ImVec2 size) {
    if(preview_restore_fault||!preview_prepare()||size.x<=0||size.y<=0)return false;
    if(preview_draw_failed) ImGui::TextDisabled("Previous preview draw failed");
    ImVec2 lo=ImGui::GetCursorScreenPos(), hi(lo.x+size.x,lo.y+size.y);
    ImGui::Dummy(size);
    if(ImGui::IsItemVisible()) {
        PreviewDraw p{static_cast<IDirect3DTexture9*>(b.texture),lo,hi,mode,gain};
        ImGui::GetWindowDrawList()->AddCallback(preview_draw,&p,sizeof(p));
        /* The callback restores its own state block; the reset marker keeps the
           DX9 backend's cached state coherent afterwards. */
        ImGui::GetWindowDrawList()->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
    }
    return true;
}
