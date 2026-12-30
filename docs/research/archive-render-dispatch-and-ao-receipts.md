# Historical ordered draw attribution and depth-dependent rendering receipts

Archive recovery pass 18, 2026-12-16. Source: archived conversation **Scope PSU Graphics Overhaul.md**, export dated 2026-12-11, conversation https://chatgpt.com/c/6b1b06f8-5dc0-83ec-9a4b-890fdf58ba78, rendered lines 4210–4699 (especially 4328–4577). Main baseline 7f4a282d18fae723e69aec506154555826a2ee62. These are historical reports of the original captures, not freshly parsed raw draws or fresh executable verification. The canonical reference for native semantics is the AOTI offline profile. See [task execution](archive-task-execution.md), [complete field datasets](archive-field-datasets.md), [material and depth coverage](archive-material-and-depth-coverage.md), [renderer design](../../graphics/research/RENDERER-DESIGN.md) and [material packet snapshot evidence](../../evidence/material-packet-snapshot.md). Do not treat early prototype versions as current implementation.

## Native ordered dispatcher: capture-level draw distribution

The v0.8.10 attempt attributed zero of 2,060 draws to four recursive task hooks (already recorded in the archive index). The subsequent v0.8.11 instrumented ordered dispatch report attributes all 2,140 draws to the native ordered system. The reported per-frame breakdown is:

| Bucket | Draws/frame | Historical observed classification |
|---|---:|---|
| 2 | 28 | Character shadow maps |
| 5 | 266 | Depth-writing environment |
| 12 | 71 | Depth-writing models |
| 13 | 77 | Additional depth-writing models |
| 14 | 33 | Non-depth-writing materials |
| 21 | 5 | Additional effects |
| 39–40 | 4 | Post-processing |
| 57–59 | 51 | UI and screen-space elements |
| Total | 535 | 2,140 over four frame-equivalents |

Arithmetic: 535 draws/frame × 4 = 2,140; 266 + 71 + 77 = 414 opaque-candidate draws/frame. The report says independently recorded native category IDs and callback attribution agreed. The archive does not preserve the individual draw tuples or per-frame variance in this report. Do not infer that other buckets cannot draw, that every draw in each bucket has the stated semantic purpose, or that a separate callback invocation is safe. These are draw counts, distinct from B15 registered callback signatures and from the earlier 515-draw scene. The existing renderer design already preserves the 266/148 aggregate and the pre-bucket-14 observation; the table restores the missing distribution.

## Native geometry ownership and late depth writes

The v0.8.12/13 report names three observed native virtual draw methods:

| RTTI label | Historical reported preferred-image method VA |
|---|---|
| TLandDisplayerTask | 0x0054E7E0 |
| TObjNpc | 0x0041A4D0 |
| TPlayerPad | 0x0051B3B0 |

These methods were reported to contain stateful operations. This is not fresh byte-level confirmation of their ABI or a proposal to hook them. Use the existing field vtable TSV and verifier to resolve slot identity and the native renderer design for current ownership. Preparation adapters 0x554190 and 0x5541C0 are independently documented in the task execution note; they can consume object flags. A render group is not a pure draw function.

The v0.8.12 capture reports 408 depth/normal replay draws, zero replay faults, zero skipped geometry, four of four GTAO phases, two of two exported AO images, and 150/150 per-pixel lighting candidates. GTAO executed before bucket 14 rather than at Present. The 31 subsequent depth-writing draws were all attributed to pre-transformed screen-space UI. That supports the observed same-frame depth boundary in that field capture only; it does not establish opaque coverage in all maps, quest effects, cutscenes or profiles. The 408 replay count is not interchangeable with the 414 native opaque-candidate count from the earlier capture.

## Historical numerical and coordinate failures

These are useful negative receipts for agents validating modern depth-aware effects, not an instruction to restore the old AO implementation.

| Capture | Raw AO mean absolute error (8-bit code units) | Raw AO p99 | Bilateral mean error |
|---|---:|---:|---:|
| v0.8.10 | 8.181 | Not reported | 0.021 |
| v0.8.12 | 9.659 | 98 | 0.021 |
| v0.8.13 | 0.097 | 1 | 0.014 |

The v0.8.10 GPU capture executed all four accumulation phases at 1920×1080, with 401 depth/normal replay draws and zero reported rendering faults, yet the raw AO map disagreed substantially with the CPU reference. The bilateral pass agreed closely. The later cosine-domain horizon integral rewrite was reported equivalent across 100,000 randomized horizon configurations; subsequent GPU capture showed much lower error. The report also claims 99.9999% within one 8-bit code, but the raw arrays were not recovered here. CPU/GPU agreement did not establish correct coordinate conventions: the user observed a screen-canvas mismatch even after the numerical correction.

The v0.8.14 report distinguishes integer D3D9 raster centers and half-texel texture sample centers. It changed AO pixel identity to VPOS rather than interpolated fullscreen UV, and material upsampling to use the selected full-resolution depth sample positions rather than assume they coincide with the half-resolution AO centers. Historical coordinate tests covered 13 target dimensions including odd dimensions. The correction's full visual effect was not established in the report. Validate the actual depth and viewport conventions independently in any current implementation.

The four-phase v0.8.9 diagnostic evaluated different angular/radial jitter against the **same** frozen depth/normal snapshot: 48 probes/phase, 192 total, FP16 accumulation then bilateral denoising. It was not temporal reprojection, did not establish motion-vector validity, and is not a GPU performance budget. The material replay attempted in v0.8.13/14 rejected all 148 packets and did not export either comparison image; the later evidence identifies dynamic/write-only vertex buffers. See the existing snapshot evidence for exact buffer ranges and admission constraints rather than duplicating them here.

## Disposition

This pass adds previously unretained historical draw distribution and numerical receipts, alongside already-established owner constraints. Cross-checked the existing renderer design, early capture note, task execution, material coverage, scene precision and packet snapshot documentation. The native-method names and reported addresses are archival observations, not fresh static verification. The original ZIP capture payloads were not parsed. No new runtime hooks, executable changes, shader edits, proprietary assets, raw logs, code tests or Windows testing. Source references identify the specific archived session and line range so the distinction between recovered reports and primary captures remains visible.

## Companion exact capture data

The subsequent E19 observation audit confirmed that [runtime-render-buckets-0812.json](../../graphics/research/runtime-render-buckets-0812.json) survives unchanged as a structured historical observation. Consult it for its exact per-method counts and bucket identities; do not conflate its capture with the earlier rounded per-frame v0.8.11 narrative in this note. See [E19 observation payload reconciliation](archive-catalogue-reconciliation.md#follow-up--e19-observation-payloads).
