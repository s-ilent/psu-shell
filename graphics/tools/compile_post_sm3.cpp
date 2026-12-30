// Windows SDK D3DCompile, no game/device required. Compile the actual
// editable source at the same shader models and flags as the live executor.
#include <windows.h>
#include <d3dcompiler.h>
#include <cstdio>
struct Entry { const wchar_t* path; const char* entry; const char* target; };
#define B(e) {L"graphics/shaders/post/bloom.hlsl", #e, "ps_3_0"}
#define D(e) {L"graphics/shaders/post/dof.hlsl", #e, "ps_3_0"}
int main() {
    const Entry entries[] = {
        B(ExtractDownsample), B(Downsample), B(Upsample), B(UpsampleBlend), B(AddBloom),
        {L"graphics/shaders/post/bloom.hlsl", "FullscreenVS", "vs_3_0"},
        B(DisplayGrade), B(DisplayCopy), B(GT7DisplayGrade), B(LinearExtractDownsample), B(LinearOpticalExtract), B(LinearOpticalComposite), B(RawGlowView), B(GlowAdd), B(GT7BakeLUT), B(GT7DisplayLUT), B(LinearOpticalLUT), B(OpticalExtract), B(OpticalGaussian),
        B(OpticalDownsample), B(OpticalStreak), B(OpticalMix), B(GlowSnapshot),
        D(Prepare), D(ClassicBlur), D(DiskH1), D(DiskH2), D(DiskV1), D(DiskV2),
        D(ClassicComposite), D(DiskComposite), D(ReducePrepared), D(MultiComposite),
        D(DiskH1Fold9), D(DiskH1Fold13), D(DiskH2Fold9), D(DiskH2Fold13), D(DiskV1Pair9), D(DiskV1Pair13), D(DiskV2Pair9), D(DiskV2Pair13), D(DiskV1Pair15), D(DiskV2Pair15),
        {L"graphics/shaders/post/dof.hlsl", "DofVS", "vs_3_0"},
    };
    unsigned failed=0;
    for (const auto& e : entries) {
        ID3DBlob *code=nullptr,*error=nullptr;
        HRESULT hr=D3DCompileFromFile(e.path,nullptr,D3D_COMPILE_STANDARD_FILE_INCLUDE,
            e.entry,e.target,0,0,&code,&error);
        if (FAILED(hr) || !code) {
            std::fprintf(stderr,"FAIL %s %s HRESULT=%08lx\n",e.entry,e.target,(unsigned long)hr);
            ++failed;
        } else {
            std::printf("PASS %s %s %zu bytes\n",e.entry,e.target,code->GetBufferSize());
        }
        if(error) {
            std::fwrite(error->GetBufferPointer(),1,error->GetBufferSize(),stderr);
            error->Release();
        }
        if(code) code->Release();
    }
    std::printf("%zu entry points; %u failures\n",sizeof(entries)/sizeof(entries[0]),failed);
    return failed?1:0;
}
