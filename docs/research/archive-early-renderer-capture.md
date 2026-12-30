# Recovered early renderer capture — shader identities and draw-state census

Archive recovery pass 8, 2026-12-16. Recovered owner Library `graphics0826.zip`, SHA256 7e7e249f42aac3a6651a0bc69be851e233bfa2e5bd6c66e2a82a80783851bfe2. Despite the archive name, the log/shader members have ZIP timestamps 2026-12-11; no earlier capture date inferred. The archived trace identifies Track A 0.2.2 and 0.3, with native detail capture enabled for the latter. All observations below are re-parsed historical data, not new gameplay or GPU testing.

Source receipts:
- psu-graphics-trace.log: 2ccb892390efc5a85b2a1d80b7b14e34a46bae6857f65ada6bcf350c7f1239ff
- psu-graphics-capture-1.log: 0eadf301f6bd63593477b242fdb2daaa12831a3ee27f564826ead21a97191c80
- psu-graphics-capture-2.log: decaa6ba9aaf25ef3b5192e6d2fc5cbcecd0199985ed694be0df3eb29797e860
- PsuIlluminusOff.exe: 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32

Complement [shader manager table](../../graphics/research/shader-manager-table.json), [shader contract census](../../graphics/research/SHADER-CONTRACT-CENSUS.md), and [fixed-function ownership](../../evidence/fixed-function-shader-ownership.md). Those sources preserve native slot identities and other material evidence; this note preserves exact captured runtime bytecode identities and denominators without importing raw shader binaries or logs. The static assembly census includes additional stages not captured here. No claim of complete archive-to-runtime operand parity.

## Runtime shader identities

Each shader_name record is followed by a create_vs or create_ps record with the same object pointer. All 38 associations were resolved to their archived binary member using version, byte count and FNV-1a. Independently verified all 30 distinct binary files against their filename length, first DWORD version and full-byte FNV-1a. All 30 SHA256 identities are distinct (16 VS, 14 PS); the repeated identities below refer to the same dumped bytes. No pointer values preserved. VS version 0xFFFE0101 and PS 0xFFFF0200.

| Slot | Name | Stage | Bytes | FNV-1a | SHA256 |
|---|---|---|---:|---|---|
| 0 | ShadowPlayerRigid | VS | 284 | 0xC6A7DD32 | c3e4f074626f1b4fb2e9a8842974162cad8d05e4daa238687b037df5663c6e60 |
| 0 | ShadowPlayerRigid | PS | 140 | 0xF17EEE4D | f7fffbc86a5247cb3df830e45be7aad74e9bdcf4eb7986e4c3fe408527ff29e8 |
| 1 | ShadowPlayerBone | VS | 1132 | 0xB629BBCD | 8f5596a836464583a445b4691197e7f73208cecfd0903b00892fd523e81f120f |
| 1 | ShadowPlayerBone | PS | 140 | 0xF17EEE4D | f7fffbc86a5247cb3df830e45be7aad74e9bdcf4eb7986e4c3fe408527ff29e8 |
| 2 | SceneC1T0 | VS | 416 | 0x53BCA4FA | 57da3b179cdee23655a952bca8dbe8d0fce667e079a77e3bbf39ffd271458e18 |
| 2 | SceneC1T0 | PS | 1004 | 0x12245DD2 | 60419f29ded0f4f1cda1e23c9ade638fbfa1486d85b3abe70886dbf28dcb7715 |
| 3 | SceneC2T0 | VS | 440 | 0x114284F2 | 79325106841d2df68882afdc0f8cc4badd042b237f43875d6cfd97638499d6f0 |
| 3 | SceneC2T0 | PS | 1032 | 0x657AD10E | 40ac46bb0b5d65a0f9210e47f1848a609dd4c976a6bde0ba85568f8c238f0d79 |
| 4 | SceneC1T1 | VS | 528 | 0xB0C0ED12 | 27be3359f05bed04cc733588e6892c70ecd20ddebbcf99aff257b416b0beefde |
| 4 | SceneC1T1 | PS | 1048 | 0xAAF6D94A | 00f6d164060581bc65e9edc0c6c2cd6e0e7c453fb324dbb86ceac3daafe8370f |
| 5 | SceneC2T1 | VS | 528 | 0x37351A4F | e0115cc1602d22fa9af3a0ea4663ec8097e96c1671dbee17261b097c7280f523 |
| 5 | SceneC2T1 | PS | 1048 | 0x1F25E532 | 0526b42bad79be96149628333e95b0c326c9dea6c878ebb55ffe41d633ec3dfe |
| 6 | SceneC1T2 | VS | 664 | 0xA82FCD8A | f263c90e92818ddd496181a3b690f31d71e9f9339f202abd056db76f714b4bc5 |
| 6 | SceneC1T2 | PS | 1160 | 0xD35C08C0 | 5b889721e8dcee947e071760e18a5fa6e14aa31caf2d80e5e75b4a5aad2413de |
| 7 | SceneC1T2_Desert | VS | 620 | 0x11DD0A6F | 173840935637ec04613a62a240f3d972965a39af7688e23825da37daf18d734a |
| 7 | SceneC1T2_Desert | PS | 1120 | 0xC8BD4A32 | 403d11552dbec6f1373458623067a4968f18f50fdd2a1b3e1ad2171c625413d7 |
| 8 | SceneC2T2 | VS | 592 | 0xEAEFAFEB | ce3b5fadc42ea747e9b576dcb74cd6d9a76ee70ec7c0612c10d9b12b9b83b1d2 |
| 8 | SceneC2T2 | PS | 1120 | 0xC8BD4A32 | 403d11552dbec6f1373458623067a4968f18f50fdd2a1b3e1ad2171c625413d7 |
| 9 | SceneN | VS | 836 | 0x1D480A25 | 8435c21705e5d0be371daeb1fd6afb41aed3dc7b2f03b12fdc027d5bcb919ba9 |
| 9 | SceneN | PS | 960 | 0x5FD8A91B | e7c4a0c5db5d0ffe6b1cb6ed92fbeaef4989f27e127f5570b4fe2ae1c8e57da2 |
| 10 | SceneT1N | VS | 924 | 0x8485166D | 5dbda3fcd5aa7836e171228ba3de5319297b8b2a71e575dbb7834458200f334f |
| 10 | SceneT1N | PS | 996 | 0xC46334CF | f8b11db81de9f301ce7473a620a8b8c5d9a044c8ed6e200416994632a83195ed |
| 11 | SceneT1 | VS | 572 | 0x3A8A054A | f5faebcba44c16363aa1fffcebf7695020adfc0f11856bed8200222f67dbc434 |
| 11 | SceneT1 | PS | 1048 | 0xAAF6D94A | 00f6d164060581bc65e9edc0c6c2cd6e0e7c453fb324dbb86ceac3daafe8370f |
| 12 | SceneUserMatCallback | VS | 664 | 0xA82FCD8A | f263c90e92818ddd496181a3b690f31d71e9f9339f202abd056db76f714b4bc5 |
| 12 | SceneUserMatCallback | PS | 1108 | 0x9738C5B9 | 13d6e66d6ba2ba46aa8f094c38372b950b1cb38ed20a7807843c0cb97043c427 |
| 13 | SceneC2T1Add | VS | 528 | 0xB0C0ED12 | 27be3359f05bed04cc733588e6892c70ecd20ddebbcf99aff257b416b0beefde |
| 13 | SceneC2T1Add | PS | 1048 | 0xAAF6D94A | 00f6d164060581bc65e9edc0c6c2cd6e0e7c453fb324dbb86ceac3daafe8370f |
| 14 | VelocityPlayerRigid | VS | 764 | 0x15CD9384 | 1b52cc945dfd104bb9b7b738f48933fb6fbc6f340a94da2de1c1d66f4bf812d5 |
| 14 | VelocityPlayerRigid | PS | 112 | 0xF7571319 | 7eee307676c8b7ec49a5fa7b42bdc64d7d29239406928105d513c9a2240ff297 |
| 15 | VelocityPlayerBone | VS | 2224 | 0xC04ACAF2 | 2bf4d37c598654de78ff28070b3892b9f5e45ff52eb563534bf49e0f84fe2861 |
| 15 | VelocityPlayerBone | PS | 112 | 0xF7571319 | 7eee307676c8b7ec49a5fa7b42bdc64d7d29239406928105d513c9a2240ff297 |
| 16 | VelocityMap | VS | 160 | 0x1E77B78A | 37dca38755b0f2d6c5b5d396201134f0f11186f0e60e5574e8587861cce5dcb1 |
| 16 | VelocityMap | PS | 500 | 0xEBD3B9A5 | a0fdb4219867a903adafaa1e61dbcfe4cc0ff4a3f106be3ccc1664c4fea6c55b |
| 17 | GlareFirstStage | VS | 160 | 0xFC5A564E | 37e8170c80a5687e885bfe9293ab7dab7cb187bb874630a2e671bcfce2fd016a |
| 17 | GlareFirstStage | PS | 624 | 0xAE3289D5 | 17e6ef03ea15d7f2aecd00f2186ddda1d748dadfa7112df3edbdaa08da5e4dec |
| 18 | GlareSecondStage | VS | 160 | 0x1E77B78A | 37dca38755b0f2d6c5b5d396201134f0f11186f0e60e5574e8587861cce5dcb1 |
| 18 | GlareSecondStage | PS | 420 | 0x849BD759 | 3d1749361d113cc22d57378d13a33068fdcd479ef8e66570b2ed10b7a79bd475 |

Do not collapse native slot identities solely on byte equality. Material bindings and state are separate contracts.

## Two three-frame capture windows

| Observation | Frames 1056–1058 | Frames 1202–1204 |
|---|---:|---:|
| Log lines | 9152 | 9169 |
| Draw state records | 2802 | 2860 |
| Indexed draw records | 2637 | 2602 |
| UP draw records | 165 | 258 |
| Both shader pointers null | 1698 | 1769 |
| Both shader pointers non-null | 1104 | 1091 |
| 1024x1024 RT format 111 / depth 75 | 84 | 84 |
| 3840x2160 RT format 21 / depth 75 | 2718 | 2776 |

All six observed Presents returned zero HRESULT, no detail truncation, AF disabled. Backbuffer format 22, depth 75; windowed 3840x2160, samples 0. Numeric D3D9 formats 21=A8R8G8B8, 22=X8R8G8B8, 75=D24S8, 111=R16F. No active MSAA in these captures, despite capability probes reporting 2/4/8 samples supported. Runtime coverage is conditional on the logged native boundaries, not an exhaustive D3D API capture.

Named shader draws (VS/PS names identical within each recorded draw):

| Name | Capture 1 | Capture 2 |
|---|---:|---:|
| ShadowPlayerRigid | 48 | 48 |
| ShadowPlayerBone | 36 | 36 |
| SceneC1T0 | 72 | 60 |
| SceneC2T0 | 6 | 3 |
| SceneC1T1 | 912 | 929 |
| SceneC2T1 | 24 | 9 |
| SceneT1 | 6 | 6 |

No recorded named glare or velocity shader draws in these six frames, although both families were created. Negative observation limited to these windows. Shadow draw records used the 1024x1024 R16F target; no PCF/filtering or depth-comparison semantics inferred solely from the target.

Fixed-function (both shader pointers null) FVF counts:

| FVF | Capture 1 | Capture 2 |
|---|---:|---:|
| 0x142 | 1185 | 1139 |
| 0x11A | 156 | 156 |
| 0x144 | 156 | 237 |
| 0x42 | 78 | 75 |
| 0x21A | 51 | 51 |
| 0x1C2 | 39 | 66 |
| 0x112 | 24 | 24 |
| 0x44 | 6 | 18 |
| 0x102 | 3 | 3 |

Across 5662 draw-state records, 3467 had both shaders null. This is a count of calls, not pixels, GPU time, or eligible replacement coverage. Existing ownership work applies narrower admission gates. Native draw site counts: 0x724947 indexed 2637/2602, 0x71D582 153/246, 0x49DF24 6/6, 0x49DD4C 3/3, 0x71DF21 3/3. Each frame logs four full-resolution target transitions at 0x49E218, 0x49E2D1, 0x49DC1A, 0x49DD62 and one 1024-square depth binding at 0x5D0969. These site IDs are observations, not decoded function ownership. Keep distinct from the later owner-aware render-bucket capture.

No raw retail asset, executable, bytecode or log committed. No new game execution or runtime feature validation. This preserves a source receipt for the early observations and exact runtime identity mapping.

## Captured compiler metadata follow-up

[Pass 31](archive-runtime-shader-ctab.md) parses all 30 actual created shaders' CTAB and token streams. See the [constant-table inventory](archive-runtime-shader-ctab.tsv) for compiler names, register ranges and shapes; 38/38 static stage contracts match the compared fields. No draw-time value or GPU parity claim.
