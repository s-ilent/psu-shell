# Texture quality and shadow selection: three-build comparison

Refs #44/#82. Supplements the pinned offline SETTINGS.md, SETTINGS-SAMPLER-SHADOW.md and SETTINGS-SHADOW-OWNERS.md. Three distinct supplied game images; the online-named aliases are byte-identical. Preferred-image VAs, not interchangeable patch addresses. SHA identities and raw code bounds in verify_texture_shadow_settings.py. Static disassembly only; no assets or game execution.

## LOW_TEX: Reduced and Compressed converge

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Runtime mode DWORD | 9A3B00 | 992F98 | 9CAA68 |
| Saved mode DWORD | 9A3B20 | 992FB8 | 9CAA88 |
| Mode-to-texture call | 77416B | 75799A | 78494A |
| Texture sink | 71EF20 | 71B210 | 748BE0 |
| Raw runtime mode operands | 18 | 18 | 19 |
| Raw saved mode operands | 5 | 5 | 5 |

The offline loop at 773F10 takes ECX owner and four stack args, RET 10h. It reads texture records (source stride 14h, destination stride 60h) and forwards mode-derived flags to the sink (eight stack args, caller cleanup). 77411C..774151 sets flag 8000h for either 1 or 2, zero for 0,3,4,5; then ORs bit 0. The optimized online and PSUC loops implement the same logic at 75796C..75798D and 78491C..78493D (compare 1 or 2, merge branch). Mode 3/5 only enter their sampler override path; mode 4 does not. Source-loading helper 773DB0 runs before the mode-to-flag logic; it receives name, descriptor/output pointers and fourth argument, not the mode. The equivalent downstream texture sink is called directly only once in each file-backed code range. All three agree on the format selection and descriptor dimension request.

The 19th PSUC mode operand at 4DFF85 is a real extra caller: 4DFF83 reads the mode and forwards it unchanged as third stack argument at 4DFF8F -> 773DD0. This four-stack-argument wrapper (plain RET) passes it through 773DEE -> 7847D0, reaching the same texture loop. The other 18 raw operands correspond to ten known load-context reads (some share a call site) and the temporary mode substitution/save/restore paths; raw operands are not distinct texture instances. No independent size-halving behaviour established. The two labels have identical downstream flags, not proven whole-program equivalence.

### Correction to SETTINGS.md

At offline 71F025 the default format register EBX is initialized to 0x15 (D3DFMT_A8R8G8B8), **not zero**. This is byte-identical in the two other builds at sink+0x105. The descriptor low-byte minus 2 dispatch table at sink+0x214 is identical; types 2/5/19 select DXT1 when bit 8000h is set, types 4/20 select DXT3. If the bit is clear, bit 10000h selects A4R4G4B4 (0x1A); otherwise EBX remains A8R8G8B8. Other dispatched types select A8R8G8B8. The observed loop does not pass bit 10000h for these modes. A zero descriptor +18h takes the separate non-Ex loader; do not generalize these requests to it.

The Ex request at offline 71F097..71F0C1 (analogous offsets in other builds) passes the WORD width and height from record +1Ch/+1Eh directly; the local mip count is derived from the filter preset. The pre-conversion helpers 73B040/73B140 operate on the source descriptor and construct the intermediate DDS-shaped payload (128-byte header overhead, 124-byte DDS_HEADER size, original dimensions, format-dependent FourCC). Neither receives the LOW_TEX mode. Thus this branch changes requested GPU format, not requested dimensions. Even Normal can request expansion of a source compressed texture to RGBA8. Whether D3DX actually creates the requested resource on a device is a separate runtime question.

Theoretical base-level storage for 1024x1024: RGBA8 4 MiB, DXT1 0.5 MiB, DXT3 1 MiB. No measured VRAM or timing. Preserve the original INI values, labels, and default Normal. Do not relabel Reduced as half-resolution. Keep mip/AF temporary mode replacement and material exclusions in mind; those paths can suppress the compression request.

## SHADOW_LEVEL: same observed equivalence of 2 and 3 across builds

| Boundary | Offline | Online-named | PSUC |
|---|---|---|---|
| Effective getter | 5D05D0 | 5D10D0 | 5E3350 |
| Player gate | 51C3F0 | 51C6B0 | 527AE0 |
| Object threshold | 512BF2 | 512C32 | 51DE32 |
| Enemy threshold | 623048 | 623FC8 | 6395C8 |
| Configuration copy call | 5D04E0 | 5D0FE0 | 5E3268 |
| Owner global | D5E8EC | B64B0C | B9E504 |

All three getters have exactly ten raw direct E8 call candidates, reviewed at the immediate consumer boundary. Seven consumers reduce level to zero/nonzero (main render dispatch, four land paths, begin/end); one uses >=5 (objects), one >=4 (enemies), and player gate branches only on 0, 1, other. No distinction between 2 (Party) and 3 (All players) at any of these ten direct boundaries. In all three player gates, level 1 compares player +30h with local identity; higher levels admit identity, party-member predicate or context byte ==3. The identity sent to the party helper comes from +334h offline but +338h online and PSUC. Preserve per-build offsets. The latter context check is not a check for shadow level 3. The getter still checks capabilities and resources before returning owner +88h.

### Party membership fallback (follow-up)

The full 90-byte player selection bodies and their direct party-helper edges are now pinned. The helper at 0x504C30 (offline), 0x504A40 (online-named) and 0x50F670 (PSUC) is byte-identical except for its party-owner global (0xD5DDB0 / 0xB63FC0 / 0xB9D9B0). EDX is the identity, AL result, plain RET. If the party owner is absent it returns true immediately, even for a zero identity. If present, a zero identity returns false; otherwise it compares six DWORDs at owner+0x38+i*0xC0 and returns true on a match. Consequently both level 2 and level 3 can admit every otherwise eligible character when there is no party owner. When a party owner exists both levels apply the same membership predicate and the same contextual exception. This is a concrete conditional equivalence, not proof of final visibility or of the absence of all other shadow consumers.

Hidden flags: constructor copy bytes after config getter are identical, copying +6E0/+6E4/+6E8 into +88/+8C/+90 respectively. Effective getter tail returns only +88h. Each owner global has 18 raw code operands. Offline manual review identifies publication/clear/free, matrix +40h, resource +30h, saved render/depth surfaces +80/+84 and saved context +34; no positive +8C/+90 read established in those immediate owner references. The equivalent counts in the other builds are not a full semantic proof of alias equivalence. This is bounded evidence; other aliases, virtual dispatch, data references, and runtime access are not excluded. Keep hidden flags unexposed, and don't remove Party or All players from the editor yet.

## Verification and scope

Run: python3 research/compatibility/verify_texture_shadow_settings.py /path/to/reference.zip /path/to/PSUC.exe

Local PASS on supplied files: three pinned identities plus duplicate alias equality, 30 direct shadow getter candidates and gate prefixes, three format/mode/size receipts, 55 raw runtime mode operands, 15 saved-mode operands, 54 shadow-owner operands, three constructor copy edges, PSUC extra load and forwarding edge. Also verified three complete 90-byte player gates, three party call edges and three full 55-byte party predicates. Exact executed script Git blob 93643ca049a84845384c8d8cbf133384c51b0a29. Some wider manual disassembly observations (source helper internals and shadow owner immediate-use classifications) are not individually asserted by this verifier. No patch, UI, INI, game asset, runtime or Windows test changes. Share with C/I; retain existing labels and stored values until a distinct consumer or runtime behavior is demonstrated.

## Settings closure checklist item 2: SHADOW_LEVEL

The fixed #44 checklist requires resolving the six configured values, not further shadow-renderer research. Rechecked the actual three pinned executables. Startup at 5D020A / 5D0D0A / 5E2F6A reads config+6E0h and tests zero only; constructor copies the same value into owner+88h. The native effective getter is subject to the previously mapped capability/resource/context gates.

| Stored level | Observed native selection policy, subject to other gates |
|---:|---|
| 0 | Disabled |
| 1 | Local identity only |
| 2 | Local identity or party predicate or context exception |
| 3 | Same predicate as 2 |
| 4 | Same player predicate as 2/3, plus eligible enemy components |
| 5 | Same as 4, plus eligible object models |

Levels 2 and 3 are not separate player-selection policies on the observed paths. The party predicate admits any identity if the party owner is absent, otherwise requires a nonzero matching member; the context byte ==3 is not the configured shadow level. Levels 4 and 5 do not override that player predicate. The original map allocation is 1024x1024 in the pinned offline path regardless of nonzero level; this is coverage, not map resolution.

Expanded bounded census across every file-backed PE section: no absolute getter address anywhere; no E9 rel32 tail jump to getter in first code section; exactly ten E8 candidates per image (all decoded as calls, seven zero/nonzero, one player 0/1/other, one >=4 and one >=5). 18 absolute owner-pointer operands per image, all in first code section. The config field itself has exactly one absolute address operand per image (reader store), no byte-interior address literals. Direct relative config+6E0h reads at startup and constructor are confirmed. No claim of exhaustive arbitrary indirect pointer flows. This strengthens the existing party-helper and gate receipts rather than inventing a distinction from the launcher labels.

Disposition: item 2 complete as a functional mapping with bounded equivalence of levels 2/3. Preserve all original stored values and defaults; keep original labels for compatibility but document that Party and All players share the same native selection in these builds. Do not promise all players, enemies or objects cast shadows irrespective of other eligibility. No change to runtime or editor. No Windows visual test. Separate hidden flags are checklist items 3 and 4, not investigated further in this increment.

Reproduction: python3 research/compatibility/verify_shadow_level_closure.py /path/to/reference.zip /path/to/PSUC.exe. Local PASS all three identities and alias equality, 30 exact direct call positions, 54 owner operands, three config operands, 15 gate byte receipts, absence of getter literals and E9 jumps. Exact executed blob be7c36515314b52b1d24871c591484a0ddee2bad.
