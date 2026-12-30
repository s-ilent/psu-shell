# PSU Xbox 360 screen effects — activation and selective blur

Source: supplied decrypted XEX, SHA-256 `7734e7b159e4771e827fd6571aafa6c5096ff2ea2841937df53127f256482eb4`. Original PSU build, not confirmed AOTI. Static PowerPC analysis only. Code VA mapping is VA - 0x82000000 + 0x3000; initialized data mapping used for RTTI is VA - 0x82000000 - 0x5000. All assembly excerpts are included for audit; some ranges overlap. No original executable included.

## Global DoF

Draw routine 0x8219D558 called at 0x821F310C. Device, expected render target and render mode 5 required. Signed mode global 0x828F7B74: negative disables, 1 uses (.993,142.857,1), other nonnegative values use (.990,100,.85). Values are threshold, multiplier and cap before cubing. The name of render mode 5 is not established. Direct store scan of the code section finds eight candidates; assembly confirms their base registers. Indirect stores are not ruled out.

| RTTI class | Set site/value | Cleanup site/value |
|---|---|---|
| TEndingCtrl | 0x8216BD4C / -1 | 0x8216B888 / 0 |
| TDressShop | 0x823541DC / -1 | 0x82354274 / 0 |
| TEndRollCtrl | 0x823609B4 / -1 | 0x823604E4 / 0 |
| TLobbyCounterManager | 0x82394480 / 1 | 0x82394560 / 0 |

The resets write zero directly rather than restoring a saved previous mode. Do not infer a stack or nested scope policy. See validation.json for RTTI chains.

### Old parameter path is independent

TYPDParamDepthOfField callback 0x821A9078 calls 0x8219D3B0 (call site 0x821A90C0), copies 20 bytes into 0x828F7B60 and sets bit 0 at 0x828F7B7C. The old callback at 0x8219D408 selects this override or default 0x82715EF0, scales integer count at +8 by 0x82715EEC and conditionally calls render-state reset 0x822E1388. No drawing in this callback. The separate global DoF draw does not use these parameter blocks. Default setter 0x8219D398 has calls from 0x8226413C and 0x82264160. Initialized data at 0x82715EF0 contains (-200,-100,0,1,.5); initialization and setters can overwrite it. Override clear 0x8219D3F0 exists; exact lifetime unproven. Do not route authored legacy DoF count into global console effect.

## TBlur controller

TYPDParamBlur callback 0x821A76A8 gates on context/data validity and helper 0x821A28B8, then calls 0x8219B258 at 0x821A76F8 with mode 1 and the first authored float (opacity). Setter sets flags 0x82715EC8 bit 0x80 and writes object offsets +0x34 mode, +0x28 opacity. Update 0x8219B288 consumes override, or defaults +0x38/+0x2C, writing current mode +0x30 and opacity +0x24. Mode changes set history-invalid bit 0; every update clears override bit 0x80. Constructor defaults mode 2, opacity .9. An override must be reissued to persist across updates. Actual authored scheduling remains unverified.

## Selective blur

Pre 0x8219C960 and post 0x8219CA18: mode 2, nonzero low 16 bits of group 31 count, bit 4 clear, and not both 0x20 and 0x40 set. Then prefer alpha when 0x20 clear; otherwise stencil when 0x40 clear. Separate path when both set and 0x10 clear is unreachable through these dispatchers because the admission predicate has already rejected both set. Direct BL scan finds only these callers for all six handlers; indirect callers not excluded. Mode 1 only post, when (flags & 0xA)==0. Post reset call 0x822E1388 is on some paths, not all.

| Path | Pre | Post |
|---|---|---|
| Alpha | 0x8219B830 | 0x8219B9F0 |
| Stencil | 0x8219BEE8 | 0x8219BF88 |
| Separate | 0x8219C488 | 0x8219C520 |
| Global temporal | none | 0x8219B3C8 |

Capability initialization at 0x8219B058 sets 0x68, clears 0x18 if descriptor +0x20 bit 0x800 and +0x3C bit 4 set; under this gate clears 0x20 if +0x20 bit 0x80 and byte 0x828F7ACE nonzero; clears 0x40 if +0x88 & 5 == 5 and byte 0x828F7ACF nonzero. Exact capability names unknown. Quality init 0x8219AF8C sets flags 0x6 for option 0, inserts 0x4 into mask 0x6 for option 1; >=2 doesn't change those bits in this snippet. Separate legacy DoF and glare scalars stored at 0x8219B038 and 0x8219B040. Don't conflate these with global DoF mode.

Stencil pre clears stencil (clear mask 0x20), enables it, compare ALWAYS (7), reference 1, depth-pass REPLACE (2), fail/depth-fail KEEP (0). Post switches compare GREATER (4), reference 0, depth-pass KEEP, then disables stencil after extraction. Register bit positions checked against Xenia's registers.h and xenos.h (https://github.com/xenia-project/xenia/tree/master/src/xenia/gpu). Effective comparison operand order/masks and any per-draw overrides not independently verified. Do not assert exact selected pixel set yet.

Alpha post: resolve scene to texture 0, extract with SRC_ALPHA/ZERO, resolve scratch to texture 2 (0x8219BC44), clear scratch (0x8219BC78), bind texture 2 (0x8219BC9C–0x8219BCC8), draw with quantized complementary opacity (0x8219BD20), switch subtractive blend (0x8219BD40), resolve to texture 1 (0x8219BD78), bind/draw texture 1 (0x8219BDB4), change additive state (0x8219BDD0), resolve to texture 2 (0x8219BE08), restore scene, conditional final draw (0x8219BE58). The second texture 2 sample is the just-resolved image, not established previous history. Exact resolve clear flags, destination alpha, subtraction order and cross-frame resource content require further study. Do not replace with a guessed masked temporal lerp. Stencil variant follows related multi-pass structure with different extraction and resolve flags.

## Glare controller

Initialization 0x8219DA80 passes tag 0x594E5200 ('YNR\\0') to helper 0x825EC9E8; default parameter pointer 0x828F7B84, override 0x828F7B88. Cleanup 0x8219DB28 clears default pointer. Pre/post gate on available parameters, positive quality threshold, group 34 work and exclusion flag. Tag is not proof of file extension. Exact authored direction records and caller lifecycle remain open.

## Reproduction

`python verify.py /path/to/decrypted.xex` (Python standard library). Checks 5,073 disassembly words against raw bytes, scans 1,556,621 code words for direct stores/calls, resolves four RTTI chains, executes the integer branch subranges of both blur dispatchers for 4,096 combinations (four modes, 256 low flag values, empty/nonempty group), compares with independent high-level predicate. Calls are mocked; no GPU commands executed. Three high-level controller smoke checks, not differential PPC validation of the updater. `reference.py` is a policy model, not a renderer. Full runtime and indirect xrefs remain unverified. No production repository changes.