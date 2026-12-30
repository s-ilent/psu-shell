# Original RATE: effect tiers, particle emission and auxiliary model records

Refs #44/#43/#3/#2/#82. Extends [SETTINGS.md](../aoti-offline/SETTINGS.md) and the POSTEFFECT owner research (#166). Exact three supplied game identities, byte-identical earlier online aliases. Preferred-image VAs. Static research, not a new implementation.

## Complete bounded RATE operand inventory

Original RATE stored 0/1/2 (High/Medium/Low), missing default 0, normalized to runtime +0Ch as 2/1/0. Four raw absolute operand hits in the first code section of each image, independently verified by disassembly:

| Consumer | Offline | Earlier online | PSUC |
|---|---|---|---|
| Runtime RATE DWORD | 9A3AF8 | 992F90 | 9CAA60 |
| TObjLODModelPlayer constructor read | 420807 | 420B97 | 420D27 |
| Post-effect initialization read | 49B313 | 49B293 | 49E2A3 |
| TYPDSystem virtual method read | 4B0582 | 4B04F2 | 4B3722 |
| Lens-flare/context callback read | 5E8BE1 | 5E9721 | 5FC881 |

This is not a complete census of indirect accesses; the shared scalar helper below reads via an explicit runtime-record argument. All four direct paths found in each build, no claim that RATE cannot influence other operations transitively.

## Scalar and startup flags

49AF50 / 49AED0 / 49DEE0 (EAX runtime record, x87 ST0 result, plain RET) returns 1.0, 0.66 or 0.33. Exact float bit patterns 3F800000 / 3F28F5C3 / 3EA8F5C3. This helper has one direct call in each image, from shared effect initialization (49B30E / 49B28E / 49E29E). On the normal path ESI=0. After the eight paired initialization callbacks succeed, the RATE dispatch changes the following flags (all three builds agree). High leaves those bits as initialized; no unconditional clearing/re-enabling of effects.

| Owner and offline flag | High (runtime 2) | Medium (1) | Low (0) |
|---|---|---|---|
| TLensflare D5D004 | unchanged | (old & ~6) OR 4 | (old & ~6) OR 2 |
| TBlur 96A8D4 | unchanged | (old & ~2) OR 4 | old OR 6 |
| TVolumeShadow D5D018 | unchanged | old OR 2 | old OR 2 |
| TScreenSwing D5D020 | unchanged | old OR 2 | old OR 2 |

TBlur constructor installs primary RTTI vtable 8AD720; its +10/+14 methods 49BD10/49BD40 gate mode 2 on bit 2 (mask 4) being clear, and the +14 method gates mode 1 on mask 0Ah (includes bit 1). Thus Medium excludes mode 2, Low excludes both on this path. Other resource/context flags still matter. TVolumeShadow primary vtable 8AD880, +10 method 4A1B00 rejects mask 3; Medium and Low suppress that observed path. This is a separate volume-shadow effect, NOT proof that all native shadow maps are disabled. The previously verified screen-swing draw mask 3 similarly rejects the Medium/Low bit. TLensflare primary vtable 8AD7D0, +10 method 49FD50 rejects mask 12h; bit 2 (mask 4) selects the alternative call 49F5F0 at 49FDB8 rather than the longer ordinary draw path. Do not infer exact visual parity of that alternative; Low suppresses the observed draw, Medium selects the alternative subject to other gates. Six RTTI identities per build and selected downstream mask bodies pinned.

DoF scalar written to 96A8E4 / 959D6C / 991DCCh at the end of initialization. TDepthOfField virtual +10 method 49D980 / 49D8F0 / 4A09A0 reads active parameter block +8, multiplies by scalar, calls original float-to-int conversion and exits for nonpositive results. Earlier offline work pinned the loop. This is a quality-scaled pass count, not a universal post-processing count or a recommendation to increase the global scalar.

## Particle emission: a positive additional RATE consumer

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| TYPDSystem primary vtable | 8AE04C | 896D84 | 8C8B6C |
| +C0h virtual method | 4B0570 | 4B04E0 | 4B3710 |
| Generation routine | 7C3CB0 | 7A5470 | 7D22D0 |
| Direct generation caller | 7C63FD | 7A7BBD | 7D4A1D |
| Quality virtual dispatch in generation | 7C3DDC | 7A559C | 7D23FC |
| Scale application | 7C3E39 | 7A55F9 | 7D2459 |

The TYPDSystem method (ECX=this, two output pointers on stack, RET 8) copies +20h/+24h to the outputs and returns the identical quality scalar in ST0, but reads the global RATE itself rather than the shared helper's argument. Not all callers use the return: offline 4A4BB4, 4A68C2, 4A8108, 4A839D discard ST0 immediately while using output fields (manual inspection of candidates, no full virtual-owner census). In the generation function, ECX owner; stack state pointer and scalar, see 7C63FD. Owner +10h supplies the virtual interface; the caller stores ST0 at local +30h. This is an independently verified virtual slot and arithmetic consumer; no assertion that every dynamic implementation is TYPDSystem.

Offline 7C3D22 multiplies input scalar by emitter descriptor +14h into local +20h (generation amount); descriptor +2Ch bit 40000h skips the spatial attenuation branch entirely. Otherwise a transformed position yields absolute Z at local +14h, and the two interface outputs are stored at +24h and +1Ch. The comparisons at 7C3DE6..7C3E2B can reject emission or bypass the scalar branch. On the interpolation branch, the amount is multiplied by ((output_2 - absZ)/(output_2 - output_1)) * quality at 7C3E2D..41. Then the common path multiplies by state-related +11Ch, adds previous fractional accumulator, calls the float-to-int helper at 7C3E68, and stores the requested count. A separate descriptor bit 4000h path can replace it with a converted descriptor +14h count. The positive-count loop tests existing count [EBX+4] against owner+28h at 7C3ED0, increments existing count and local loop count at 7C43DC..EB. Fractional remainder returned to accumulator at 7C4400/05; separate one-shot flag can store -1. The core arithmetic and loop structure align across all three images. No unconditional scaling of all particle emitters, maximum counts or shader draw counts. Exact threshold units, source resource grammar, complete dynamic subtype census and visual scene impact remain open. Do not conflate this with frame-pacing or replay, which must not repeat particle generation per render.

## TObjLODModelPlayer auxiliary allocation

All three constructors (420770 / 420B00 / 420C90) retain object+1E8 source pointer copied from +174h if present, +1F0 count, +1EC allocated array. Full High signed WORD count, half rounded toward zero for Medium, zero Low. Positive count allocates 2Ch*count+4, initializes array of 2Ch-byte records and iterates original selected count. This is not proof of mesh polygon-count scaling. Offline population copies several existing object fields to a temporary input block, initializes 2D vector fields in each record and calls 420610; that routine uses vector and angular math (FPATAN, stores angle WORD +26h), so the record is not simply an extra model mesh. Precise role and asset record meaning unresolved. High already uses complete source count at this allocation boundary: do not exceed it through a generalized RATE boost. Cross-profile constructor/loop windows verified, no execution or new capacity change.

## Later lens-flare callback difference

An additional callback in a table of 12-byte records has function pointer at 993D60 / 9831F8 / 9BB6A0, target 5E8BB0 / 5E96F0 / 5FC850. Offline obtains TQuestScriptVM via RTTI dynamic cast and clears bit 400h in associated object's +38h when present; then reads RATE. Its paired preceding callback sets that bit and TLensflare disable mask 2 and clears a global context byte. Later callback sets context byte to 1 and replaces lens-flare bits 1/2 as follows:

| RATE | Offline | Earlier online and PSUC |
|---|---|---|
| High | OR 2 (draw blocked by mask 12h) | OR 4 (alternative path) |
| Medium | OR 4 | OR 4 |
| Low | OR 2 | OR 2 |

All cases first AND with FFFFFFF9h. Offline has additional conditional JNE at 5E8BF8 which routes High to OR 2; both later images omit that jump. This is a callback-specific behavioral difference, not a global High-quality lens flare failure or proof of deliberate fix. Callback table entry and state branch pinned; full script/event identity and runtime reachability unverified. Startup RATE policy remains identical. Don't globally patch lens-flare flag to hide this difference.

## Suggested settings help

Keep original 0/1/2 values and default; proposed concise wording for Track I: "Adjust particle generation and original screen-effect quality." Additional technical note may describe model-related auxiliary records and tiered pass disabling; not a claim of polygon LOD, FPS or particle percentage. Separate independent enhancements from original RATE. No schema/runtime changes.

## Verification

Run python3 research/compatibility/verify_rate_profiles.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS on three pinned identities and duplicate alias equality: 39 instruction-span digests (128-bit SHA-256 prefixes backed by full file hashes), 12 exact absolute operand positions, 18 RTTI types, 18 scalar float reads, three callback table entries, particle and DoF virtual slots and constructor vtable stores, 9 direct-call census edges, six conversion call edges and three particle virtual dispatch signatures. Exact executed Git blob 66d61af94dfea2f5b86cba1f2f9c574a6a1e11cb. Initial verifier run passed offline and online but failed a transcribed PSUC constructor digest; corrected from pinned bytes and reran all three PASS. Wider interpretations of offline population and callback context are manual disassembly, not machine-emulated runtime tests. No original PSU or pristine retail online image, Windows visual/particle count or performance acceptance. No executable, raw assets, INI or DLL changes.

## Particle capacity follow-up

[PARTICLE-CAPACITY.md](PARTICLE-CAPACITY.md) establishes the TYPDSystem constructor defaults 200/300 (absolute transformed depth), ordinary emission's near-depth RATE bypass, descriptor-derived per-emitter capacity, 272-byte records and optional 64-byte parallel storage, capacity-dependent render resource requests, discarded whole births at exhaustion and swap-with-last retirement. Do not globally scale RATE or assume stable particle indices. Three-profile read-only verifier PASS; no runtime changes.
