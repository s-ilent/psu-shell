# Native sampler profiles, material overrides and mip allocation

Refs #44/#3/#43/#82. Extends [offline sampler evidence](../aoti-offline/SETTINGS-SAMPLER-SHADOW.md) and [texture/shadow profile evidence](SETTINGS-TEXTURE-SHADOW.md). Three pinned supplied game identities, earlier online aliases identical. Preferred-image VAs. Research only; no new hook, renderer or settings change.

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| Preset apply (stage,min/mip preset,mag preset) | 71EA90 | 71AD80 | 748750 |
| Min/mip/max table | 92F2F0 | 9192E0 | 9512F0 |
| Mag table | 92F35C | 91934C | 95135C |
| Texture record binder | 71EB60 | 71AE50 | 748820 |
| Current-list indexed binder | 71EC80 | 71AF70 | 748940 |
| Filter suppression setter | 71EA80 | 71AD70 | 748740 |
| Texture binding suppression setter | 71EA70 | 71AD60 | 748730 |
| Filter suppression DWORD | A5DE28 | A4D6E8 | A85AE8 |
| Texture binding suppression DWORD | A5DE2C | A4D6EC | A85AEC |
| Sampler reset | 71FF40 | 71C120 | 749AF0 |
| Sampler setter | 71FF70 | 71C150 | 749B20 |
| Cache base | D6DA00 | B6F160 | BA8C60 |
| D3DX texture conversion | 71EF20 | 71B210 | 748BE0 |

All nine established min/mip preset triples and first three mag entries match byte-for-byte across profiles. Preset indices 0..8 have (min,mip) = (1,0),(2,0),(1,1),(1,2),(2,1),(2,2),(3,0),(3,1),(3,2), respectively; MAXANISOTROPY always 1. Mag indices 0/1/2 map to 1/2/3. These are D3DTEXF_POINT/LINEAR/ANISOTROPIC values 1/2/3; NONE=0. The preset wrapper reads min/mip and mag indices as WORDs, calls native setter for state IDs 6,7,10,5. Three DWORD stack args, caller cleanup, plain RET. No general safe-range check established for malformed indices. The cache setter takes three DWORD args, caller cleanup, plain RET; index (stage*14+state)*12, dirty DWORD +0, last requested value +4. It calls IDirect3DDevice9::SetSamplerState at vtable +114h (slot 69) when value changes or dirty==1, then clears dirty and stores the requested value without checking HRESULT. Reset sets dirty=1 and next two DWORDs=0 for eight groups of fourteen records. Two direct reset call candidates per profile. Raw direct E8 counts: 8 setter, 19 preset apply, 2 record binder, 26 current-list binder per profile. The latter can tail-jump record binder; raw direct calls are not total runtime coverage.

## Independent material override scope

Ordinary binder takes stage, record pointer, caller cleanup; rejects signed stage >=4, no new negative-stage guard asserted. If record nonnull and filter suppression global zero, loads WORDs record+4Ch/+4Eh and applies preset. Separately checks texture-binding suppression global before calling native SetTexture wrapper with record+20h. Null-record path changes stage states and unbinds if not suppressed. Thus filter suppression does not mean texture binding suppression.

Two material paths per profile explicitly override default texture filtering when a local path value equals 10h and material flags include 02000000h. Offline 4FE2A7..4FE335 reads WORDs material+18h/+1Ah and applies them at stage zero (call 4FE2BF); 72EE02..72EE90 reads WORDs relative to EBX+10h/+12h and applies them at stage ESI (call 72EE1B). EBX in second path is an interior record pointer, not assumed same object base. Then each sets filter suppression=1, configures optional state IDs 8/9 (LOD bias and maximum mip level) under separate 04000000h/08000000h flags, invokes indexed binder, and clears suppression=0. Even when the local path is not 10h, these material routines reset states 8/9 and clear suppression after bind. No nested save/restore of suppression is established.

| Boundary | Offline | Earlier online | PSUC |
|---|---|---|---|
| First material preset call | 4FE2BF | 4FDF5F | 50886F |
| First suppression on/off | 4FE2C6 / 4FE330 | 4FDF66 / 4FDFD0 | 508876 / 5088E0 |
| First indexed bind | 4FE329 | 4FDFC9 | 5088D9 |
| Second material preset call | 72EE1B | 72AFFB | 7589EB |
| Second suppression on/off | 72EE22 / 72EE8B | 72B002 / 72B06B | 7589F2 / 758A5B |
| Second indexed bind | 72EE84 | 72B064 | 758A54 |

These are the four direct calls to the filter suppression setter in each code section. Full 142-byte scopes pinned. Special passes account for most other preset callers, including known shadow border and post-effect paths. Separate shadow texture binding suppression toggles at offline 5D0A0A/5D0A3A, online 5D150A/5D153A, PSUC 5E378A/5E37BA; they set 1 then 0 and are the only direct calls to that setter in the scanned section. Do not confuse this with the filter flag. Shadow state requires explicit treatment, not global AF.

## MIPMAP / ANISOTROPIC_FILTER selection

Full setting-to-mode branches pinned at 54CF84/54DA68/559BD8. Two absolute runtime byte operands for MIPMAP (+8) and one for AF (+9) in each code section. On this load path MIPMAP nonzero takes precedence and saves LOW_TEX then selects internal mode 3; otherwise AF nonzero saves LOW_TEX then selects 5. After loader call the code re-tests MIPMAP alone before restoring saved mode. AF-only leaves mode 5 at this boundary in all three, not only offline. Later global writers may change it. This is a scoped static state leak candidate, not a reproduced memory/visual bug; mode 5 can affect subsequent texture records and omit the mode 1/2 compression flag.

Per-record texture load guard (77403F..77411C / 7578F8..757970 / 7848A8..784920) is equivalent in meaning, earlier online/PSUC bytes identical. In modes 3/5 the default exception predicate checks case-sensitive name bytes [0..1] == sa or [3..5] == dvz/dvn; a nonnull optional callback is invoked with name pointer and its AL result replaces (not ORs with) that predicate. Only when final predicate is zero are min/mip and mag overridden to 5/1 (mode3) or 8/1 (mode5). Name categories are not proven from payloads; don't label them UI or decals without actual texture assets. No exception-free global override. For mode 3/5 the path omits the compression flag selected by modes 1/2, independently of exception result.

## Mip allocation is not the same as sampling

Conversion function stores filter indices, derives additional descriptor fields +50h/+54h/+58h/+5Ch, initializes local mip-count argument FFFFFFFFh, changes it to zero for selected presets (1 and 6), then passes it to D3DXCreateTextureFromFileInMemoryEx at 71F0C1/71B3B1/748D81. Import name and direct call edge verified in each profile. This argument is the sixth argument (MipLevels), not Filter/MipFilter. Filter and MipFilter arguments both FFFFFFFFh. Usage 0, pool 1. Both 0 and D3DX_DEFAULT request a complete mip chain under [Microsoft's documented D3DX API](https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxcreatetexturefromfileinmemoryex). The separately derived descriptor anisotropy-like values 2/4 do not become MAXANISOTROPY in the observed binder: the table value remains 1. Do not assume one mip level or memory savings when native MIPMAP is off; the ordinary sampling and material overrides remain separate. Separate native non-Ex path and actual driver texture level counts not tested. No complete resource-type allocation census.

## Concrete relevance to the current enhancement

At main 694db58a0f04ea9fbcfdb02ba7961978e0e7f609, modules/mesh_filter.inc has both min==2 early gate in mf_begin and min==2 in mf_eligible. Therefore the native anisotropic-min preset (min=3, max=1) is rejected even though it has not received useful higher anisotropy. The existing enhancement covers native linear-min ordinary textures, not native anisotropic-min ones. This is a source-level eligibility mismatch, not proof of coverage or cause of the maintainer's observed AF failure on a particular scene. Recommend C admits min=2 or min=3 for otherwise eligible material textures, preserves original min/mag/mip/LOD policy where not intentionally overridden, restores the actual original max/min before returning to native cache, avoids shadow/RT/depth/special textures, and verifies all shared indexed draw routes. Existing hook queries state/texture and performs COM work per eligible draw, so C should also evaluate overhead before broadening the scope. Do not add a second sampler owner or mutate the table globally. A direct device override left in place risks disagreeing with the native request cache; its next identical request may be suppressed. Tests should include native AF on and off, both settings on, native anisotropic max1/linear-min, material override, restoration/error/reset, and actual nonzero applied counters and floor/wall visual comparison. No implementation change made by research track.

Suggested help for existing native settings, for I review: MIPMAP — "Use smoother filtering between mip levels." AF — "Request anisotropic minification for eligible textures." Keep original encoding and distinguish modern higher-AF feature; native maximum 1 and path precedence warrant an explanatory tooltip, not range expansion.

## Reproduction

Run python3 research/compatibility/verify_sampler_profiles.py /path/to/reference.zip /path/to/PSUC.exe.

Local PASS three pinned identities, duplicate alias equality, 39 span digests (128-bit SHA-256 prefixes backed by full file hashes), 90 preset DWORDs, complete material scope/setting restore spans, 12 material toggle call candidates, 6 shadow texture-suppression call candidates, explicit material preset and bind edges, 12 preset-to-sampler edges, cache COM slot and import name receipts. Exact committed/locally executed script Git blob 3e217d1fd2250e18b1fd1f76a61aac86228aef2d. Manual disassembly interpretations and source review are not native execution; no Windows, device, current integrated build A/B or performance measurements. Original PSU and pristine retail online still unavailable. No binaries, captures, game code, schema or runtime settings changed.
