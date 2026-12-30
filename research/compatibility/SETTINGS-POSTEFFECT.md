# Native POSTEFFECT owners and capability gates

Refs #44/#43/#3/#82. Follows the four original flag clears in [SETTINGS.md](../aoti-offline/SETTINGS.md) and preserves their provenance. Three exact supplied executable identities; online-named aliases identical. Preferred-image VAs. No runtime implementation or native execution.

| Class (RTTI) | Offline gate / vtable | Earlier online gate / vtable | PSUC gate / vtable |
|---|---|---|---|
| TGlare | 49DF80 / 8AD798 | 49DF30 / 8964D0 | 4A0FE0 / 8C82B8 |
| TLensflare | 49F130 / 8AD7D0 | 49F0A0 / 896508 | 4A2150 / 8C82F0 |
| TScreenSwing | 4A2580 / 8AD8C0 | 4A24E0 / 8965F8 | 4A5590 / 8C83E0 |
| TTransparent | 4B2B60 / 8AE1A4 | 4B2AE0 / 896EDC | 4B5D10 / 8C8CC4 |

## Shared initialization, not a per-draw INI test

Offline 49AF70 checks native device and resource readiness; virtual +1Ch at 49AFB4 (IDirect3DDevice9 slot 7 GetDeviceCaps) writes caps to D51060. 49B23A..49B294 creates render-target textures with device +5Ch (slot 23 CreateTexture); one branch uses half dimensions at 49B273/276. 49B2D8 passes EAX=8, ECX=886C78 to 4C5CC0 (no stack arguments, plain RET). Eight paired init/teardown callbacks, 8-byte stride, run first callback in each pair if nonnull, fail on AL zero. The dispatcher body is identical in all three. Earlier online table 86F770, dispatcher 4C5A90; PSUC 89D770, dispatcher 4C9DE0. Offline reverse teardown at 49B3E0 starts at 886CB0 and invokes second callback of each pair, then releases shared resources. The POSTEFFECT-dependent four occupy zero-based pair indices 3..6; this is initialization, not a per-frame setting poll.

Owner association verified through constructor vtable stores and RTTI complete-object locator, plus downstream reads of the same flag in the corresponding rendering methods. Offline constructors at 49E050,49F210,4A2690,4B2C10; singleton globals D5CFF0/D5D000/D5D01C/D5D064 published by the adjacent allocators and cleared by paired teardown. The four gate bodies are identical after substituting the explicit relocated global operands.

## Capability dependencies

| Class | Offline flag | Disable bit set initially | Conditions for clearing it when POSTEFFECT != 0 |
|---|---|---|---|
| TGlare | D5CFFC | 0 | Nonnull D51034/D51044/D5104C |
| TLensflare | D5D004 | 4 | Nonnull D51044/D5104C, D5CFD8 >= 8, D51080 bit 7 |
| TScreenSwing | D5D020 | 0 | Nonnull D51034/D51044/D5104C, D51080 bit 11, (D5108C & C0h)==C0h, (D51090 & C0h)==C0h |
| TTransparent | D5D068 | 0 | Nonnull D51044 |

Other-profile flags are respectively B6320C/14/30/78 and B9CBCC/D4/F0/B9CC38 (full addresses in verifier). The POSTEFFECT byte is 9A3AEF/992F87/9CAA57. Four direct raw operands in each code section; no assertion about every indirect reference. Gate functions use globals, no explicit stack args, plain RET; AL returns nonzero in the observed initialization paths. Every gate sets its disable bit first, so the effect remains disabled when the setting is off or a required resource/capability fails. Other flag bits are preserved.

The caps fields are D3DCAPS9 +20h (PrimitiveMiscCaps), +2Ch (SrcBlendCaps), +30h (DestBlendCaps). Offline 49B1D3..49B208 selects D5CFD8=8,1,4,0 from the selected D3DFORMAT value (21,25,26,other); these correspond to A8R8G8B8, A1R5G5B5, A4R4G4B4 or no recognized alpha-bit depth. Lensflare therefore has a separate 8-bit alpha requirement in this initialization route. Do not infer successful runtime resource allocation from a requested setting.

## Positive rendering consumers

| Class | Offline +10h / +14h or helper | Read mask |
|---|---|---|
| TGlare | 49E1B0 / 49E250 | 1, skip when set |
| TLensflare | 49FD50 (+10h) | 12h, skip when either bit set; further gates |
| TScreenSwing | 4A2B50 / 4A2D30 | 3, skip when either bit set; bit 2 additionally required |
| TTransparent | 4B2D80 / 4B2DB0 -> helpers 4B2E00/4B2E60 | 3, skip when either bit set |

These are concrete state/dispatch dependencies, not a promise of visible effect in all scenes. TTransparent is the dedicated screen-effect class: the two observed methods test native context counts and a float at +20h before invoking helper paths that read/set render-target state and draw. It is not a global material-alpha switch. Exact artistic effect still needs live capture. Other native flags also influence rendering; the existing RATE branch after shared initialization sets other disable bits in TLensflare and TScreenSwing, and TDepthOfField has separate pass-count control at 49D9A7. Do not advertise POSTEFFECT as enabling/disabling every post-process pass or all material transparency. Do not attach modern GTAO/bloom/AA/etc. to it without explicit design coordination. Maintain existing startup/reset ownership; no live INI reinitialization verified.

Suggested concise help, for I to review: "Enable original glare, lens flare and screen effects." Preserve original encoding 0/1, default 1. No schema edit in this research branch.

## Verification

`python3 research/compatibility/verify_posteffect.py /path/to/reference.zip /path/to/PSUC.exe`

Local PASS on three exact game hashes and duplicate alias equality, 12 complete gate bodies, 12 RTTI identities and constructor stores, 12 callback entries, three identical 45-byte dispatcher bodies/direct call edges, three exact setting-operand censuses, 12 downstream flag reference counts and selected render masks. Exact tested Git blob 06e0397127122cffe7f67f2063ae355cdb2a4280. The deeper offline resource/teardown and capability interpretation is manual disassembly, not a separately executable test. No Windows, device, visual or runtime-setting test; no original PSU or pristine retail online image available.
