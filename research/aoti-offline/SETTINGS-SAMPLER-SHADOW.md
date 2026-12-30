# Original sampler policy, shadow level gates and language lifetime

Reference: pinned AOTI offline executable (SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). Addresses are preferred-image VAs. This research continues SETTINGS-AUDIO-LANGUAGE.md and SETTINGS.md; no executable modification. Audio research is now owned by Track H (#49). Static evidence below does not establish driver or visual results.

## Texture settings reach the real sampler

Earlier work stopped at texture modes 3/5. 0x54CF84 selects mode 3 if MIPMAP is nonzero, otherwise 0x54CFA5 selects mode 5 if ANISOTROPIC_FILTER is nonzero. Both save LOW_TEX before replacement; the former restores it after processing, the latter does not at this particular call site. This precedence is path-specific, not a global claim about every texture.

0x773F10 (ECX owner, four stack arguments, RET 0x10) iterates 0x14-byte source records and 0x60-byte destination texture records. Mode is stack argument 3 (EBP+0x10). Source +8/+0xA supply two filter WORDs, unless source flag 0x200 zeroes them at 0x773FCA. Texture header format checks at 0x774001..0x774039 may replace the first with 1. At 0x77403F modes 3/5 enter a name/classification gate: names beginning with "sa", or with "dvz"/"dvn" at offsets 3..5, are exempt; optional virtual classifier at 0x7740F5 can override that result. Names' semantic meaning remains unresolved. For non-exempt entries the code writes filter pair (5,1) for mode 3 and (8,1) for mode 5 at 0x774102..0x77411C. Call 0x77416B passes both WORDs to 0x71EF20.

0x71EF20 (eight stack arguments, caller cleanup, plain RET) writes those indices to texture record +0x4C/+0x4E at 0x71EF7E/0x71EF3B. It also computes separate fields at +0x50/+0x54/+0x58/+0x5C, including numeric 2 and 4 at +0x5C for some indices. Their role in other consumers is not fully mapped. Do not confuse these derived fields with the actual table-driven MAXANISOTROPY request.

At 0x71EBF0 the texture-list binding helper takes stage, list and index on stack, computes base+0x60*index, and calls 0x71EB60 (stage, record; plain RET, caller cleanup). When record is non-null and override global 0xA5DE28 is zero, the binder reads +0x4C/+0x4E and invokes 0x71EA90 (three stack arguments: stage, min/mip preset, mag index). 0x71EA90 reads a three-DWORD tuple (12-byte stride) at 0x92F2F0 and forwards sampler state IDs 6 (MINFILTER), 7 (MIPFILTER), 10 (MAXANISOTROPY) to 0x71FF70; separate table at 0x92F35C supplies MAGFILTER (state 5). The first three mag entries are Point, Linear, Anisotropic. No blanket bounds claim for other indices.

| Preset index | Minification | Mip filtering | Max anisotropy |
|---:|---|---|---:|
| 0 | Point | None | 1 |
| 1 | Linear | None | 1 |
| 2 | Point | Point | 1 |
| 3 | Point | Linear | 1 |
| 4 | Linear | Point | 1 |
| 5 | Linear | Linear | 1 |
| 6 | Anisotropic | None | 1 |
| 7 | Anisotropic | Point | 1 |
| 8 | Anisotropic | Linear | 1 |

All nine original tuples request MAXANISOTROPY=1, including those with anisotropic minification. The observed mode 3 path requests linear min/mag/mip filtering; mode 5 requests anisotropic minification, linear mag/mip filtering, and max anisotropy 1. These conclusions apply to eligible records through this original binder, not every draw, and depend on the table remaining unchanged at runtime. No 2x/4x hardware request is established by the separate descriptor fields. The plugin's higher anisotropic policy is therefore a meaningful independent enhancement. Do not silently modify the stock table or turn this research into a new patch owner.

## Shared sampler cache and texture lifetime

0x71FF70 accepts sampler, state and value as three DWORD stack arguments; saves ESI/EDI and EBX when making the COM call; returns with plain RET. Cache index = (sampler*14+state)*12. Reset 0x71FF40 initializes eight groups of fourteen records at 0xD6DA00, setting dirty=1 and next two DWORDs zero. The setter compares requested value to +4, bypasses repeated identical requests unless dirty=1, and uses IDirect3DDevice9 pointer 0xD6D9E0. At 0x71FFAA vtable byte offset +0x114 (slot 69) receives self, sampler, state, value (SetSamplerState). It stores the requested value and clears dirty without checking HRESULT. This is a request cache, not a device-state readback. A plugin altering state outside this owner must account for suppressed native writes and reset/rebind behavior; coordinate through C/E's existing render dispatcher. Observed cache reset callers 0x720537/0x720B9B. Observed texture-list bind callers 0x71CD96/0x71CFF5. Material-specific and post-effect overrides also call 0x71EA90; do not assume the INI path controls all rendering.

## Shadow level selection

0x5D05D0 is a no-explicit-argument effective-level getter, result EAX, plain RET. It gates on shader capability globals (thresholds 0xFFFE0100 and 0xFFFF0200), non-null resources 0xD5E900/0xD5E8F4, shadow owner 0xD5E8EC and its +0x30 resource, absence of low two bits of 0xD5E8F0 and null 0xD60F6C. Failure returns zero. Success returns owner+0x88 (copied from SHADOW_LEVEL by 0x5D04E9); this is not an unconditional raw setting getter.

0x51C3F0 takes object in EDX, returns EAX/AL and plain RET. Zero disables; level 1 compares object+0x30 to global 0x9A3890; levels above 1 admit matching identity or additional membership/context tests (object+0x334 passed to 0x504C30, or byte at 0x9A5046+20*index == 3). The helper does not distinguish levels 2 and 3 here. Calls 0x51B3B6 and 0x51B436 pass their ECX object as EDX. This supports a selective identity/membership filter but does not establish the full Self/Party/All players semantics across contexts.

0x512BD0 (ECX object, plain RET/tail call) checks object+0x1A4 and render-state global 0x96D1C0 == 2, then at 0x512BF2 requires effective level >=5 before selecting a shadow-associated callback 0x5D1050 through 0x6CBE90. 0x623048 requires >=4 to enter one branch under the same render-state value; other conditions apply. These match the direction of the original high-tier labels, but class identities and exact caster/receiver masks remain unresolved. SHADOW_OBJ and SHADOW_TARGET are still copied into +0x8C/+0x90; no confirmed final consumers yet. Leave hidden controls unexposed.

## Language resource-state lifetime

0x4F1AA0 is an explicit no-argument getter, EAX result, plain RET: when enabled and pointer 0xD5D990 non-null, returns the pointed DWORD, otherwise fallback 0xD5D9DC. 0x4F1A20 clears sixteen DWORD slots at 0xD5D998..0xD5D9D4; if pointer non-null calls 0x762640 with one argument (caller cleanup), clears pointer, then clears enabled byte 0xD5D9D8. Called from teardown at 0x477268. This complements the previously mapped allocation in 0x4F1950. Additional indirect writers and language asset availability remain unclassified; no language-list expansion or live-switch implementation.

## Verification

Run `python3 research/aoti-offline/verify_settings_sampler_shadow.py /path/to/reference.zip`. Local run on supplied ZIP passed 17 SHA-256 instruction spans, 22 call edges, all nine sampler presets, first three magnification entries and COM dispatch encoding. Script Git blob a1ed6d396ced59a8cd08617e3cde3b47856a936d. The host test used the same PE mapping logic as the shared native verifier; it is static analysis, not native execution. No UI, INI, plugin or default changes. WORDWRAP still has no verified consumer. Next priority: native shadow category owners, remaining hidden settings, original keyboard and online.exe writers, and runtime confirmation of original sampler behavior.

## Cross-build material/sampler follow-up

[SETTINGS-SAMPLER-PROFILES.md](../compatibility/SETTINGS-SAMPLER-PROFILES.md) verifies the same preset tables, sampler cache, material filter-suppression scopes and MIPMAP-first/AF-only mode-restore asymmetry across all three supplied game images. It also maps the texture-name exception predicate and confirms D3DX requests a full mip chain on the observed creation path, regardless of its zero/default level-count selection. The current mesh-filter eligibility check excludes native anisotropic-minification textures with maximum 1; forwarded to Track C for implementation and Windows acceptance, not patched here. Keep native filter overrides and cache ownership separate from the modern higher-AF setting.
