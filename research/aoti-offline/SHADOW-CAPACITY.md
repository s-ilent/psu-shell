# Shadow resolution capacity: transactional pair prototype

Reference: pinned AOTI offline executable (SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). All addresses are preferred-image VAs. Supplements [EXTRA-LIMITS.md](EXTRA-LIMITS.md), [SETTINGS-SAMPLER-SHADOW.md](SETTINGS-SAMPLER-SHADOW.md). **Research-only: no installed hooks, settings, runtime behavior or release changes.**

## Native resource and call topology

0x5D01E0 is a no-explicit-argument setup function, result AL, plain RET. The call at 0x477021 ignores the result before calling 0x49AF70. Setup gates on device and native shadow level, gets current render-target/depth descriptions, retrieves IDirect3D9 and device creation parameters, and checks original color candidates R16F/R32F against format/depth compatibility. Reaching candidate 21 bypasses creation. Do not claim support for that fallback. The native texture HRESULT is not used directly; it tests the published pointer after 0x5D032C. 0x5D0367 creates depth without a subsequent depth-HRESULT gate. 0x5D037D publishes the texture alias before 0x5D0382 acquires surface level 0. No matched-pair success check before AL=1 at 0x5D0385.

| Global | Lifetime/meaning |
|---|---|
| 0xA6C760 | borrowed native D3D9 device |
| 0xD5E900 | owning texture reference |
| 0xD5E8F4 | owning depth-surface reference |
| 0xD5E8FC | owning texture-level surface reference |
| 0xD5DA40 | borrowed published texture alias, no extra AddRef at publication |
| 0xD5E8EC | TShadowMap owner, separately destroyed |
| 0xD6D9E0 | D3D9 device used by auxiliary border draw |

0x47725E -> 0x5D0390 (plain RET) clears alias, releases texture/depth/surface, clears each and destroys owner. 0x4F342A -> 0x5D08B0 begins the shadow pass, saves attachments in owner +0x80/+0x84, binds shadow depth and surface, uses width/height 1024 at 0x5D09B4; 0x4F3439 -> 0x5D0A30 draws border and restores original viewport/attachments. Direct-call receipts for these four edges pass. Native reset/recreation beyond these paths is not yet established. Do not attach to arbitrary device resets, publish a second independent resource owner or intercept globally shared constants.

## Exact border geometry

0x5D0AE2 loads 1024.0 from 0x909E30, loads the border from 0x9AC3AC (1.0 in the reference image) and computes 1024 minus border on x87. EAX/ECX/EDX copy the border; ESI is -1. At 0x5D0AC3 the original code calls the native FVF helper with 0x44. The vertex data at 0x5D0F66 is a triangle list, stride 20, eight triangles, 24 vertices: x,y,z,rhw,diffuse. All z=-1.0, rhw=1.0, diffuse=0xffffffff. Four strips use coordinate choices 0, border, 1024-border and 1024. The 18 literal 1024 values and six x87 far-border stores are position components, not a debug preview. Correct resizing keeps the near edge unchanged, recomputes the far edge as size-border, changes the outer edge to size, and preserves Z/RHW/color. Do not scale the whole vertex array. The actual raster coverage and projection alignment still require rendering validation.

The verifier reconstructs all 120 DWORDs' positions and symbolic source values by decoding the known stack-store instructions, correcting for four pushes and the stack adjustment before the first vertex store. It compares the recovered coordinate codes against the prototype's table. Full-span hashes guard the remaining instruction context. No original executable bytes are distributed.

## Allocation candidate

[shadow_capacity.h](shadow_capacity.h) implements the real D3D9 COM call shapes, but is deliberately unregistered. A future guarded adapter can call the original setup first, then try expansion at that exact native boundary before rendering or other consumers. Original 1024 is a strict no-op. For 2048 or 4096, validate a complete 1024 pair, matching published alias, stock color/depth/texture level descriptions and identity of GetSurfaceLevel(0). The device caps bound both dimensions; preserve the original successful color and depth formats, pool, non-MSAA policy and depth discard flag. Create texture/depth/level into local owning references, check HRESULTs and actual descriptors, and recheck the native slots before publication. Only then publish the new three owner pointers and alias on the render thread, and release the old three references. A failed candidate releases only its own refs and leaves the original pair; do not attempt 2048 silently after a failed 4096. If the stock pair is invalid or publication stale, the result reports no verified size, not successful fallback. No persistent plugin refs survive success. The 1024 no-op result denotes requested stock policy, not measured native availability. Actual driver behaviour, native reset, binding and device ownership across recreation remain acceptance gates; do not invoke after surfaces have been bound.

The future viewport adapter must use the effective allocated size at 0x5D09B4 and update only the border draw at 0x5D0F66. The geometry helper validates all 24 source vertices before writing output, then expands only their X/Y positions. A mismatch means no output write. The candidate is not sufficient to enable expansion: both adapters and sampling must be installed together, and any rejected adapter must prevent use of a nonstock pair rather than draw with stock coordinates.

## Sampling blocker and handoff

0x734A20 writes 1/1024 to 0xD6CD8C for flag 0x200000 and 1/256 for flag 0x100000. At 0x727271 / 0x727287 the material helper and indirect callback use this block. However 0x734EEE initializes the callback pointer 0xA5EB90 to 0x5E9310 (plain RET). The initial value therefore does not identify an active shader constant register. Dynamic assignments may exist via indirect pointers. The supplied executable ZIP contains no separate original shader asset or captured receiving shader bytecode; do not assert the scale is the shadow sampling step, or globally patch 1/1024 or 1024.0.

Use the existing graphics capture/renderer owner to obtain original shader bytecode (GetFunction, not only the existing FNV hash), texture bindings/actual descriptors, and VS/PS float constants for the stage-3 shadow consumers at 0x4FD177 and 0x4FE39D; include the original ShadowPlayerRigid/Bone and actual receiver variants, not just the casting shaders. Determine any baked reciprocal or half-texel offsets and compare projection at 1024/2048/4096. Capture stock first. Only after that evidence and native lifetime gates, integrate checked creation, viewport, border and sampling changes in one owner. No new per-frame scan, debug UI or separate proxy required.

## Reproduction and results

```sh
python3 research/aoti-offline/verify_shadow_capacity.py /path/to/reference.zip
clang -std=c11 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror tests/shadow_capacity_host.c -o /tmp/shadow-host
/tmp/shadow-host
/path/to/zig cc -target x86-windows-gnu -std=c11 -O2 -c tests/shadow_capacity_abi.c -o /tmp/shadow-abi.o
```

All commands passed locally. Native verifier: seven full instruction spans, four call edges, 120 stack vertex fields, source border and initial material callback. Mock COM: four format/size successes, 96 injected failures across HRESULT, null results, incorrect descriptors, capability dimensions and stale publication; reference ownership and stock no-op assertions pass. Geometry verified for all three sizes and rejected a modified input without changing output. SDK ABI: compiled an i386 COFF object using supplied Zig 0.15.2; static assertions compare struct sizes/offsets and vtable slots to D3D9 headers. No actual D3D device, native runtime or full DLL exercised. No new GUI setting or DLL build. Nominal memory (assuming 32-bit depth) for R16F+depth is 6/24/96 MiB, R32F+depth 8/32/128 MiB; replacement momentarily holds the original pair in addition. Drivers may allocate more. 
