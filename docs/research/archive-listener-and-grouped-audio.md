# Archived listener publication, grouped voices and PSUC audio correspondence

Archive recovery pass 27 (2026-12-16). Native research, not current audio feature admission. Main before recovery e6ca620f7248303a8fa9f2fdd0868fd532c75076. Five original missing Track H documents restored byte-for-byte from [camera-listener branch](https://github.com/s-ilent/psu-shell-dev/tree/64bf358e5258cbaeb8ee3d5cdd211a44d6985a27) and [PSUC receipt branch](https://github.com/s-ilent/psu-shell-dev/tree/ad41a9d002ed8af595a556d61c899d0bc5c5a9ed). They contain historical candidate implementation and acceptance records; no candidate runtime, build flag, installer, or test claims are reinstated. Prefer the current [native spatial audio](../../research/aoti-offline/SPATIAL-AUDIO.md) and [PSUC profile reference](../../research/compatibility/PSUC.md) for baseline context.

## Five native listener publication paths

The H19 analysis distinguished two-point listener publication from complete orientation, an important distinction for above/below sources and pitch/roll. The pinned offline executable is SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Re-read the camera publication routine and affine conversion with GNU objdump; independently decoded the 14 listed call edges from file-backed PE sections, all match. This is not a new exhaustive caller scan.

| Call site | Historical input source |
|---|---|
| 46E364, 63E561 | Fixed origin (0,0,-1), look (0,0,1) |
| 4ABDD4 | Selected camera [D5CF5C], two getter results |
| 51AF13 | Actor position/optional angle-derived look, potentially null look |
| 489E83 | Camera matrix path (full affine source) |

All five call 754640, which delegates at 75465A to the nullable two-point setter 76EFA0. Do not infer roll or full orientation from the fixed, actor or two-point routes. The matrix route at 489DC0 reads [D50F30], child +4, matrix +50; fallback D50FB0. Calls 780450 at 489E24, then 778FF0 at 489E39 and 489E60 to transform local zero and local +Z, publishing two points. Fresh inspection refines the historical H19 shorthand "transpose the stored 4x4": 780450 actually rearranges the first three columns of the input row-vector matrix into three rows of an affine output, synthesizing the fourth row (0,0,0,1), rather than transposing all sixteen words or inverting the matrix. 778FF0 uses row-major 3x4 with translation at +0C/+1C/+2C. The complete orientation is available at this particular producer, not established for every call of the downstream setter. Other route semantics above are preserved H19 annotations, not freshly re-derived.

## Grouped voice ownership is not ordinary world-emitter ownership

The native group initializer 7D31B0 is called at 7CD828. Each of 16 group records has stride 0x94. The 64-byte descriptor at state+59A4+0x94*group is cleared then initialized to size 0x40, with position words +59A8/+59AC zero and +59B0 selected by +D9B. Kind 5 allocation and group/layer bookkeeping are distinct from ordinary kind 4 world-source tracking. Group restart path 7D655C -> 7D3B10, 7D3B3F -> 7D3A40, 7D3AA5 -> 7D33C0. 7D3764 supplies the group-indexed descriptor to the native interface call, not the ordinary world-request decoder. H19 reported equivalent online initialization and kind-5 dispatch; online semantic observations not newly rechecked here.

Fresh read-only check: all six H19 grouped-voice byte spans (60 bytes total) match the pinned offline image. The 16x16 group traversal and grouped descriptor ownership do not establish world XYZ provenance or actual simultaneous voice counts. Keep grouped voices, neutral sounds and ordinary world-emitter requests distinct. H11's old cached token assumption was corrected in the original work: ordinary generation identifiers may be recycled, pointer identity alone is not a persistent sound identity. Current H11–H18 notes remain authoritative for the integrated ordinary lifetime and lock semantics.

## Distinct PSUC receipt

H24 retained the earlier Track F decoder and request-publication evidence for PSUC SHA-256 e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda. Five native world route returns, two explicitly neutral returns, initial/final long-lived and middle short-lived publication paths are listed in the original receipt. The publication lifetimes in that snapshot are 1800, 5 and 1800 native ticks for the three newly created request routes. These are historical source receipts, not newly checked PSUC bytes. The raw PSUC.exe and original PSU archive remained unavailable through current Library materialization; neither is admitted by this pass. Do not reuse offline/earlier-online addresses or infer cross-profile runtime parity.

## Historical source inventory

| Original document | Blob SHA |
|---|---|
| [H19.md](../../docs/track-h/H19.md) | `9aaac2730b6a5e2a12f43569d119033ee8c51f1d` |
| [H21.md](../../docs/track-h/H21.md) | `657fbe8f48307fea398d8c31d1c4adc1323dedd7` |
| [H23.md](../../docs/track-h/H23.md) | `f0b606fc58fb06a4c4ff2f61a1692ea503856a3d` |
| [H27.md](../../docs/track-h/H27.md) | `b2c7f340b525ff48418ab85e803b27b07e24b9c0` |
| [H24.md](../../docs/track-h/H24.md) | `6d0204c3e472660877fbe3fe63d91bbc02a14f29` |

H19 includes H20; H21, H23 and H27 preserve the opt-in historical test gates and negative acceptance boundaries. The actual matrix path's use in ordinary gameplay, audible localization, real backend and PSUC runtime were not established. H22/H26/H28–H30 are backend deployment/GUI integration work and remain in their source branches; not copied because they are not new native game-system findings. No fresh Windows or host integration tests, no raw assets, no patch or feature changes.
