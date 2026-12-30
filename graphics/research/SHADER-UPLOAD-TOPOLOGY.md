# C05c — Native constant upload topology and remaining evidence gates

Pinned E47 OFF executable SHA256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Read-only local GNU objdump and PE data inspection; no runtime changes. This supplements C05b, not a complete native call graph.

## Bounded direct-call census

For the exact disassembly shape CALL DWORD PTR [reg+178h/1B4h], 41 candidates exist. Ten are the previously verified direct VS/PS float upload calls. The other 31 surrounding argument/register contexts were inspected: they do not establish a final-device receiver and the four expected stack arguments (many are ordinary game-object virtual calls with ECX object and AL result). Do not treat matching slot displacement as D3D ownership. No new positively identified upload range; coverage remains 41/69 stage-register keys, not 69/69.

The new read-only verifier research/aoti-offline/verify_shader_upload_topology.py was executed locally against the pinned executable. Git blob 572d0700bd7504541e0f965ac27ba3b44dc4fef0. It reproduces the direct candidate count, ten known sites, callback initialization/override edges and stock table flags. It does not classify all indirect calls or assert the absence of writers. Register-indirect, aliased pointer, external-library and other instruction forms remain outside this exact census.

## Native callback ownership

Initialization 7215CC calls 734ED0, assigning seven callback pointers at A5EB84..A5EB9C:

| Index | Default target | Verified behaviour |
|---|---|---|
| 0 | 734DE0 | uploads VS c20–23 from context +240 and c12–15 from +340 |
| 1 | 734E20 | uploads c28–31 from argument |
| 2 | 734E40 | uploads c33–40 from argument +10 |
| 3 | 5E9310 | RET |
| 4 | 5E9310 | RET |
| 5 | 5E9310 | RET |
| 6 | 734E60 | uploads c67–82 from argument |

These are callbacks with distinct input contracts, not a generic shader constant service. The first pointer has a dedicated setter 734DD0. Four direct setter calls were found: 54E8B1/54E9E8 install the shadow-aware 54EE80, and 54E8FF/54EA3A restore 734DE0. Both world traversal variants use this scoped override; 54EE80 conditionally skips cached uploads, otherwise uploads c12–15 and, if shadow object present, composed c0–3/c4–7. It latches native cached state. Never interpret its absence on an individual draw as undefined values without proving the cache and intervening writes.

Concrete call-site contexts: 7270C5 prepares a transform context via 734C10 and calls callback 0; 7271F2 calls callback 6 after 734CA0 prepares palette storage, then 727215 calls callback 0. 4FD4C4/4FD4CB submit material blocks through callbacks 1/2 under native state gate. 727287 calls the default no-op callback 3 after 734A20; this proves a callback slot is invoked, not that it uploads any constant. Other indirect callers exist. Three default no-op entries are not evidence of three active upload producers, and their semantic purpose is unresolved. No callback addition or change is proposed here.

## Shader manager correction and selection

The stock PE data table at 895D30 contains nineteen 16-byte records with VS version FFFE0101, PS version FFFF0200 and flags 18h. At 6CC006 the loader tests flag bit 1; if clear it takes the separate CreateVertexShader/CreatePixelShader path, not D3DXCreateEffect. All nineteen stock records have that bit clear. The effect-construction branch exists, but C01's finding must NOT be read as proof that stock named materials run through D3DX effect objects. Dynamic changes/other libraries remain possible and are not ruled out.

The two world traversal variants set native selector callbacks 54ED00 and 54EB10 around object draws. 54EB10 has explicit return cases for paired slots 2–8, 11 and 12, plus negative sentinel cases; do not infer live selection of slots 9, 10 or 13 from their presence in the manager. 54ED00 has sentinel/fixed-path decisions; no claim of whole-engine selector closure. Shadow selector 5D1050 distinguishes slots 0 and 1 using mesh flags. This connects the current palette upload to the known shadow contract; it does not establish previous-pose producer existence. Prior parallel motion-vector investigation is consistent with this limitation; no claim that velocity is active or absent at runtime.

## Remaining register keys — disposition, not invented producers

| Family | Unmatched keys | Disposition |
|---|---|---|
| GlareFirstStage PS | c4–c7 | Packed native upload vs archived separate XY offsets; actual bound bytecode and register snapshot required |
| SceneN / SceneT1N VS | c16–18, c41,43,46,48,50 | Read semantics verified in archive; upload/producer unproved |
| VelocityPlayerRigid VS | c8–11, c16–19 | Current/previous transform inputs in archive, actual producer and activation unproved |
| VelocityPlayerBone VS | c41–54 | Previous palette input range partly intersects unrelated scene upload c33–40; actual previous-pose lifetime unproved |
| SceneNrm VS | c152–153 | Archived normal projection; no named manager slot or producer verified |

The groups overlap: do not sum them as disjoint keys. The distinct missing count remains 28 (4 PS, 24 VS). In particular a register range match is NOT a proof of the correct per-family upload: c39/c40 appearing inside another callback's range does not establish previous bone history.

## Next evidence rather than repeated blind scanning

Continue using existing capture owner, not new native patch sites. E47 gd_snapshot already observes actual shader pointers, target/depth, textures and render bucket; gd_fixed already logs legacy state and declaration when fixed tracing is enabled. Current capture naming depends on creation-observer history, and the record does not contain a full per-pair shader constant snapshot. A bounded follow-up should use actual manager slot ownership and GetFunction identity, then read only the archive-defined constant ranges on the original bound pair before replacement or record explicit unavailable data. Tie each snapshot to device generation, frame, bucket/site and actual shader identity; distinguish original capture from an enhanced frame; retain capture limits and report truncation; never treat absent observation as proof of dead code. No new hooks required for the currently intercepted paths; uncovered paths remain explicit.

For C05, stop re-enumerating the same direct-call shape: remaining questions are per-pass reaching values, actual bytecode, missing/unobserved activation, and broader material coverage. The original archive does not establish game activation. Source/design work can continue without resolving all those gates, but new shader or temporal behavior must not silently admit unverified contracts. C02–C04 remain on hold pending architecture coordination. No game execution, shader compilation, Windows test, build or CI in this batch.

[Archive pass 31](../../docs/research/archive-runtime-shader-ctab.md) recovered actual historical created bytecode and confirms the eight-register GlareFirstStage PS offset layout; the archive's draw windows still contain no observed named glare or velocity draws. The register discrepancy cannot be dismissed as listing-only, and no reaching-value or activation claim has been established.
