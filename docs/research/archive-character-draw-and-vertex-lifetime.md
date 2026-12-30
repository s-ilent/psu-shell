# Character draw ownership and dynamic vertex allocator — archive recovery

2026-12-16 archive recovery pass 4. Companion to [field task census](archive-field-task-tree.md) and [task execution census](archive-task-execution.md). Native reference: original supplied PsuIlluminusOff.exe SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32 (freshly extracted and hashed). Preferred image VAs. Do not interpret these as cross-profile addresses or authorization to restore obsolete replay code.

## Recovered evidence

- psu-track-b-b21-character-audit.zip SHA-256 9bc64319a85347ef07ef79cf8c3ff8dcfebd3866ac3e23189d7154cf74c356bc, README.md and track-b/character_audit.py.
- psu-track-b-b22-npc-audit.zip SHA-256 f5dbd584edc832e13d3d12eb0e383a53de21aae3d1ed7adbe6431b1ee036df14, track-b/README.md and npc_audit.py.
- psu-track-b-b23-vertex-reset.zip SHA-256 0d83d6f7927eb37f9ce0d0ad04a563354665827219c44987f23182e4392ee7de, track-b/README.md, vertex_audit.py, field-b22-npc-results.json (member SHA-256 58829b2ec49a47979796172766f8dcaf2eba5f7a6858ae572192a94e1bfd035a).
- Existing recovered tasks-field.json, first snapshot. Raw event binaries 008/009 and v9 vertex audit capture were not recovered. Results below are arithmetic/checks of archived derived JSON, not a fresh decode of raw events or new game execution.

## Shared character rendering paths

| Class | Instances in field tree | vtable | prep +0xC | draw +0x10 | draw +0x14 | draw +0x18 |
|---|---:|---|---|---|---|---|
| TObjNpc | 7 | 0089CFB4 | 0041A410 | 0041A4D0 | 0041A510 | 00512C40 |
| TObjLODModelPlayer | 17 | 0089E264 | 00512270 | 00512BD0 | 00417A20 | 00512C40 |
| TPlayerPad | 1 | 008B3BDC | 0051B370 | 0051B3B0 | 0051B430 | 0051B4C0 |

The first two classes share late draw 00512C40 and processing +0x1C at 005121E0. LOD class also directly enters common prep/draw implementations instead of NPC wrappers; counting wrapper entries alone cannot identify its work. This is verified captured vtable identity (see prior 1088-entry receipt), not a complete C++ inheritance reconstruction.

Historical B2.1 source reports player prep call 51B37C -> 535850; player draw 51B3EF/51B407/51B3D7 -> 535A20; NPC prep 41A447 -> 512270; NPC draw 41A4D3 -> 512BD0; player model dispatch 535AE3 -> 545CF0. Additional gates 4F4AC0, 4F4C50 and selected deferred path 4F4810 were added to B2.2 observation. These historical call-site claims were not all freshly rechecked.

Fresh objdump checks:
- 512270 reads object+1A4; missing value sets flag 0x400 at task+8 (byte +9 mask 4). Present value path clears 0x400 and calls virtual +0x160. Therefore preparation is stateful even without advancing skeletal motion. 535850 likewise sets or clears 0x400 on conditional paths, reads +160 and checks render group 96D1C0. Do not repeat preparation based on missing pixels alone.
- 512BD0 reads +1A4 and returns if null. Outside group 2, invokes 4F4940 with literal 0xC2F; in group 2, checks 5D05D0 result >=5, executes 6CBE90, then calls 4F4940 and 4F4AC0 before tail-jumping to 6CBF60. Exact meanings of argument and bracket calls remain unverified.
- 512C40 checks model+0xC0 via 4FE410; if result is not 1 calls 4F4C50. This is a different submission gate from the main route. These are native function/control-flow observations, not GPU-draw attribution or proof of a particular material type.

## Historical negative result: NPC flicker

B2.1 README reports user-visible animated character flicker. B2.2 README reports walking NPC flicker with camera prediction on and off. B2.2 did not change pose or rendering scheduling, and compared sampled callback outputs (masking expected consumption of preparation bit 0x100) plus selected model gate inventory. B2.3 packages the two resulting capture summaries.

| Observation | 008 | 009 | Combined |
|---|---:|---:|---:|
| Event records | 79,741 | 10,548 | 90,289 |
| Dropped records | 0 | 0 | 0 |
| Successful extra Presents | 353 | 47 | 400 |
| Paired NPC sample frames | 44 | 6 | 50 |
| TObjNpc callback keys | 616 | 84 | 700 |
| TObjLODModelPlayer callback keys | 1,496 | 204 | 1,700 |
| Total callback keys | 2,112 | 288 | 2,400 |
| Model submission calls in each half | 2,680 | 366 | 3,046 |
| Sampled prediction-enabled pairs | 15 | 6 | 21 |
| Sampled prediction-disabled pairs | 29 | 0 | 29 |
| Reported callback differences / issues | 0 | 0 | 0 |
| Observed extra update/maintenance or tick advance | 0 | 0 | 0 |

008 includes 57 model gate keys, 009 does not list model gate keys in its totals; do not impute coverage from missing keys. All observed group sequences, font counts and transient queue counters matched across 400 replay pairs. Only 5 frames had sampled full callback multiset comparisons (all matched); this is distinct from 50 NPC-specific sample frames. B2.3 reports one preparation input-flag difference with matching post-state; the summary JSON does not preserve that raw input observation. Capture 008 replay window: 5.8962876 s, 706 successful Present calls (119.5668 Hz), median CPU replay 0.8857 ms. 009: 0.7738336 s, 94 successful Present calls (120.1809 Hz), median 0.8917 ms. Capture 009 ended with focus/field-loss reason 4. Present-call cadence is not scanout or pixel correctness.

Conclusion: matching sampled task state and selected native model submission counts did not establish visual equivalence. Missing callbacks and camera prediction alone were not supported explanations for the flicker; unsampled paths, resource contents/lifetimes and actual GPU output remained possible. Do not describe this as confirmed pose correctness or resolved flicker.

## Dynamic vertex buffer allocation lifetime

B2.3 identified a frame-local allocator omitted by the preceding replay experiment. Fresh static verification using GNU objdump against the pinned PE:

| VA | Established role |
|---|---|
| 75E2B7 / 75E2CB | 0x100000-byte allocation argument and D3D device virtual +0x68 call |
| 75E2E9 -> 71F3E0 | On zero HRESULT, install buffer and 1 MiB capacity; clear both cursors |
| D6F7CC | Buffer object |
| D6F7D0 | Installed capacity in bytes |
| D6F7C8 | Next allocation offset |
| D6F7C4 | Last allocation offset |
| 71F400 | Reset both cursors to zero, without replacing buffer |
| 4776BF | Original maintenance call to reset, between 5484C0 and 75FE90 |
| 71F410 | Lock buffer at next offset, requested size and flags 0; stores last offset, advances next offset, writes output pointer, returns zero |
| 71F450 | Buffer Unlock virtual +0x30 |
| 71F460 | Return last offset |
| 71F470 | Clear buffer pointer, capacity and cursors |

The Lock call at 71F42C returns at 71F42F; no HRESULT test or capacity comparison is present in this helper before the cursor/output stores. This is an observed unchecked operation, not a claim about all caller checks or a new runtime failure. 21 direct CALL instructions to 71F410 independently counted in objdump of the image: 71D5A7, 71D748, 71E125, 71E2A1, 71E47F, 71E6B7, 71E973, 734FD3, 735129, 7352C4, 7356C2, 735802, 735981, 735B1D, 736180, 73673E, 73C3B9, 73C79E, 73CA6C, 73CC35, 73CED9. Direct call list is not complete indirect-reference census.

Implication for graphics work: geometry allocation generation, byte range, buffer identity and consumption are distinct from simulation tick or model identity. A retained pointer/callback match does not guarantee unchanged vertex contents. Main already records the reset and cursor in its symbols and replay implementation; this note adds the original allocation contract, initialization, caller census and missing historical negative result. B2.3 proposed the reset at the analogous extra-draw boundary; historical v9 diagnostic added Lock HRESULT and cursor observations. No v9 live result recovered and no claim the reset cured NPC flicker. Current native-rate work does not need to recreate historical render replay.

## Other archive dispositions

Recovered decompiled.zip (37,049 bytes, SHA-256 bb27fc9e2ac8e900a9699afc1732d921d88e14ed49b2a0970ee88270b81303a5). Exactly the archive already preserved under graphics/research/native-shaders/decompiled/; native-shaders/README.md records matching hash, 52 members (49 shader assembly files, two reconstruction notes and ga_shader.xml). No duplicate import. Existing particle-lighting-and-velocity.md already preserves motion-vector formula and silhouette selection, so no duplicate narrative. Preserve raw assembly as authoritative over reconstructed HLSL.

Main tree checked: 7ded64f1acbb8890f9c0a3a0a7d735c6f788eb54. Relevant CHARACTER-PALETTES, CHARACTER-PALETTE-PIPELINE, HIGHFPS-REPLAY-PASSES, TIMING, Track B HISTORY, renderer design and semantic symbols inspected for matching NPC and allocator anchors/results. No matching detailed B2.2 result in those checked documents; other branches may overlap. B24–B34 sampled archive retrieval attempts largely denied raw-byte materialization (B24, B25, B26, B27, B29, B32–B34; B30/B31 already failed). Audio H2/H26, Track I work package, Gems runtime logs and filelist likewise unavailable by raw-byte route in this pass. B20 recovered but mostly earlier replay reports already captured. Do not infer unseen archive contents. No DLL, raw event capture, retail assets, old injection source, or changes to runtime code committed; no fresh Windows runtime or build tests.

## Raw capture recovery follow-up

[Pass 29](archive-npc-replay-and-allocator-captures.md) recovered actual 008/009 and v9 010, plus 005/007. The earlier raw-access and no-v9-result limitations above are superseded. Only 36 of 3,046 sampled model submission calls per half in 008/009 are nested in the traced NPC callbacks. The observed entry flag difference is 0x100 -> 0x500, and all raw post-state words match. V9 shows matching reset/post order but zero cursors even before reset, three deferred-batch differences and 13 queue-counter mismatch frames. It does not prove the allocator reset resolved flicker.
