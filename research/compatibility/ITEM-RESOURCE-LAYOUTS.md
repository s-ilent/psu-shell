# Item, weapon, Photon Art and drop resource layouts

Scope: source-only observations from supplied PSU Archive Explorer snapshot `c01f86528e1ee86e363c612be27eec0e8e55d765`, under PSULib/FileClasses/Items. The tool's names are research leads, not verified native game field semantics. [Provenance and caveats](ARCHIVE-EXPLORER-REFERENCE.md); [native combat and item ownership](../../docs/research/archive-combat-item-state-topology.md). The Track I original payload set does not contain these item tables; no native/runtime verification or external source import here.

## Catalog, economy and equipment identity

| Reader / member family | Serialized structure |
|---|---|
| ItemCommonInfoFile / itemCommonInfo.xnr | Root pointers to 16-byte category descriptors and 15 two-byte selector/count pairs. Each descriptor has record pointer, total-count and subcategory-count shorts, pointers to signed-short subcategory offsets and byte lengths. Each item record is 2 bytes (rarity and sort order). The reader expands category 0 to at least 27 subcategories in memory; that is an editor policy, not the serialized count. |
| ItemPriceFile / item00ValueData | Root contains 15 count/pointer pairs. Nested category rows are 8 bytes (count, sell-ratio shorts, pointer). Final records are 8 bytes (item number and price DWORDs). No actual shop price calculation or ratio scaling established. |
| WeaponListFile / itemWeaponList | No nested pointers used. Starting at +0x10: 28 groups × 4 manufacturers × 20 signed-short model IDs; reader switches to 80 per manufacturer if member length exceeds 0x1190. The size threshold is a tool heuristic. |
| ItemSuitParamFile / itemSuitParam, itemPartsParam | Six 12-byte root descriptors, each list pointer, skipped DWORD, skipped short, count short. Each 16-byte row: appearance ushort, high-nibble category/low-nibble manufacturer, overlap/restrict bytes, ten color bytes, final byte called OrString. See character appearance references before interpreting color selectors. |
| ItemUnitParamFile / itemLineUnitParam | Four 12-byte descriptors (data pointer, byte-index pointer, index/data count shorts). Index 0xFF is absent, no index table means direct order. Head/body/extra rows 12 bytes, arm 16 bytes. All start with unit rank, armor rank, manufacturer, set ID bytes. Head: TP/MST shorts and range/PP/tech speed bytes. Arm: ATP/ATA shorts and auto-damage, striking and firearm modifiers. Body: DFP/EVP shorts and element/resistance bytes. Extra: two STA shorts, auto-recovery, PP regen, SUV and visual-effect bytes. Actual modifiers and units remain unverified. |

No generic pointer normalization policy can be inferred from these readers: ItemPriceFile uses supplied relocation positions directly while WeaponParamFile and the drop readers subtract the member base from relocation positions before reading/writing a temporary copy. Validate pointer-location and pointer-value coordinate systems with actual container data. Preserve unmapped slots and raw bytes. The source's indexed unit reader iterates max(index count, data count) even when an index array exists; do not adopt that iteration without independently checking bounds.

### Preserve serialized identity instead of editor projections

Fresh review of the actual mounted source files in the pinned Archive Explorer ZIP (same source identity as above):

- WeaponListFile.cs (SHA-256 3297fa3d66a67b8c881eb2818f3c6acece6cb000bebb550dc48ca4bf594b8864): its FromDirectory editor helper sorts **all** immediate filenames in the selected directory, looks for IW_<two-digit class>_<one-digit manufacturer>_<two-digit model>.nbl using one-based components (1..28, 1..4, 1..80), and stores the zero-based position in that sorted list, or -1 if absent. This is a source editor reconstruction convention, not proof that the native archive enumerates in that same order. Do not derive retail model IDs from an arbitrarily sorted directory, or confuse them with logical equipment slot indices.
- ItemCommonInfoFile.cs: subcategory offsets are in two-byte record units, not byte offsets. The serializer expands the projected category-zero list, regenerates contiguous subcategory offsets, casts lengths to byte and accumulates into signed short offsets. It uses the original descriptor count and a regenerated relocation list. The original file's unused or shared data and original category count are not preserved by that projection; do not infer raw count 27 from an exported editor result.
- ItemSuitParamFile.cs: the text export uses outer list index+1 as the category column, not the serialized Category nibble. Text import assigns that column to both outer list selection and Category, conflating two independently parsed fields. Binary serialization also zeroes the skipped DWORD/short of each 12-byte descriptor. Preserve raw category/manufacturer, list identity, restriction, overlap, color bytes and OrString separately; no lossless binary/text roundtrip is established.

## Weapon parameters

`WeaponParamFile.cs` (itemWeaponParam family) reads equip-packet pointer, weapon class DWORD and four manufacturer data pointers at root. The common indexed layout uses 14 logical slots per manufacturer, not the separate WeaponList model table's 20 slots. Marker DWORD 0x61726761 at +0x14 selects a variant with 80 slots and altered header ordering. Byte index 0xFF marks missing weapon. The source detects another (PSP1-labelled) variant with a heuristic on the first four bytes and derives counts by pointer differences; it explicitly rejects its inferred original-v1 variant. Do not infer version based solely on these tests.

Equip packets are 8 bytes (four signed shorts, labelled range, attack offset, sweep angle, height modifier). Weapon rows read 38 bytes:

| Offset | Reader's interpretation |
|---|---|
| 00–03 | Attack name, shot effect, model, range selector (bytes) |
| 04–09 | Min/max ATP, ATA (shorts) |
| 0A–0D | Status, status level, max targets, race mask |
| 0E | Required ATP short |
| 10–13 | Rank (low nibble) / drop element (high nibble), drop percentage, sound effect, set ID |
| 14–17 | Base PP, raw regen-related short |
| 18–25 | Seven signed stat-modifier shorts (ATP, DFP, ATA, EVP, STA, TP, MST) |

The editor displays the raw regen short as zero when zero, otherwise integer 5 * basePP / raw value, then casts to signed short. The writer inverts this projection as integer 5 * basePP / displayedRegen when nonzero, else writes zero. This is lossy even without any edit: for illustrative base PP=100, raw=251, the projected value is 1 and reserialization writes 500. Neither arithmetic operation establishes native regeneration frequency. Preserve the original raw signed short, rather than replacing it by the projected UI value. The source also repacks valid slots into sequential manufacturer records, rather than retaining original index aliases/order. Header packet-count byte is forced to at least one in ToRaw. These are tool policies, not game invariants. Preserve raw values. Its portable variant also reinterprets target/status and race/element bits; do not apply these transformations to PC assets without revision identification.

## Photon Arts and projectile data

The common hitbox table in the skill/bullet readers is a sequence of two unsigned shorts per entry. Exact physical meaning and coordinate scale not established.

| Reader | Header / indexing | Tier rows |
|---|---|---|
| ItemSkillParamFile | Tier count DWORD, hitbox/skill pointers, 7 byte indices (0xFF absent, other values divided by tier count); hitbox count inferred from pointer difference /4. | 36 bytes: per-hit unknown, PP and target bytes; attack-count short; EXP DWORD and growth short; per-hit ATP/ATA, growth, hitbox selectors and unknowns. |
| ItemBulletParamFile | Tier count DWORD, bullet/hitbox count shorts, two pointers. Checks relocation membership before accepting. Reader processes 9 groups: one entry for first group, tier count for each other group (does not iterate declared bullet count). | 36 bytes: unknown/flags, PP, element and percentage, damage/hit effect/status/status level, four shorts labelled fire delay/velocity/width/range, EXP and growth, ATP/ATA modifier/growth, bullet count, unknowns. |
| ItemTechParamFile | Tier and type count DWORDs, optional byte index pointer detected from relocation list, misc/tier pointers; 20 raw misc bytes per type; derives indexed count from final index, not a verified max. | 32 bytes: target count/channel-time bytes; six shorts (range, velocity, hitbox size, unknown, turning speed, TP modifier), TP growth short, EXP DWORD, growth and PP cost shorts, status and level, hit effect, unknowns, cast/charge time bytes. |
| RmagBulletParamFile (itemBulletParam_27MagAt) | Hitbox/status pointers and four manufacturer pointers. Manufacturer descriptor: bullet/index pointer and two shorts for index/count; index 0xFF absent. Hitbox count inferred from pointer distance, status count from distance to earliest manufacturer data divided by 7. | 0x24-byte rows with fire time, hit/status, shot count/type, speed/size/range, TP/ATA and opaque fields. Separate seven-byte status-per-element rows (neutral/fire/ice/thunder/earth/light/dark). |

These data families are likely starting points for connecting authored attack timing and effect selection with actual projectile/animation consumers, but no native mapping of time fields is asserted. Do not apply HighFPS scaling to these serialized values based on names alone.

### Portable skill layout is distinct

The same source tree includes Psp2ItemSkillParamFile.cs (SHA-256 2687adb87aef91cf33dee9f17cc3265141910f3606a323dcfa6b65de7f0a4345). Unlike the ordinary ItemSkillParamFile, the portable reader takes two pointers followed by seven byte selectors, assumes exactly three tiers, treats 0xFF as absent and divides the other selector values by three. Hitbox rows are two **signed** shorts in this variant, rather than the common reader's unsigned shorts. Its tier consumes 22 bytes: +00 three signed ATP modifier shorts; +06 ATA modifier and growth bytes; +08 four unknown bytes; +0C three PP cost bytes; +0F three signed target modifier bytes; +12 attack-count byte; +13 three hitbox selector bytes. It resolves each hitbox selector only if in range. These are source-reader field labels, not verified native calculations.

ItemSkillParamFile.IsPsp2File tests member byte 1 for 0x55 and presence of a relocation at root+baseAddr. No call to that helper or direct new Psp2ItemSkillParamFile found in the supplied C# tree; generic PsuFiles.cs dispatches itemSkillParam to ItemSkillParamFile. Do not infer working automatic portable admission from the existence of the helper. The ordinary seven-selector table's tier count comes from the data. For ItemTechParamFile, the five raw 4-byte words in its 20-byte misc record are only source comments suggesting flags, unknown, cast/hold/release sound; no decoded ID or verified sound-system join. PsuFiles.cs explicitly excludes EnemyB from the generic tech reader and MagAt from the generic bullet reader. Preserve those variants separately rather than pretending one reader covers every filename in the cohort.

## Drops

`EnemyDropFile.cs` uses root special/level drop counts (shorts) and two pointers. Special row 16 bytes: three four-byte item identifiers, two unsigned-short probabilities. Level row has enemy number, special-row index, nothing/meseta/area/tier-1 probabilities (six ushorts). Original-v1 branch reads 32-bit meseta min/max and one tier item, totaling 24 bytes. Other branch reads four more tier probabilities, 16-bit min/max and five tier items, totaling 44 decimal bytes. Source version heuristic multiplies level count by 0x44 (68 decimal) despite its actual 44-byte read; do not copy that classifier as a verified version test. Special index bounds and probability normalization require real assets. Item identifiers are explicitly assembled high-byte-first, even in these otherwise LE records.

`ObjectDropFile.cs` derives number of tier shorts from the first relocation location and root offset: (first normalized relocation - (root + 4))/2. Five count/pointer groups follow. Each entry has tierCount/2 rows, each 20 bytes: three four-byte item IDs (same high-byte-first convention) and four LE ushort probabilities. The reader assumes relocation ordering/contiguity and even tier count. No confirmed drop chance formula, RNG, online authority, or item-instance layout.

## Acquisition and join strategy

Case-insensitive leaf-name counts from the supplied gzip JSON index (path count / outer ID count; not unique payloads):

| Leaf pattern | Paths | IDs |
|---|---:|---:|
| contains itemWeaponList | 4 | 4 |
| contains itemWeaponParam | 108 | 4 |
| exact itemCommonInfo.xnr/snr/unr | 4 | 4 |
| contains item00ValueData | 1 | 1 |
| contains itemLineUnitParam | 4 | 4 |
| itemSuitParam or itemPartsParam with xnr/snr/unr suffix | 10 | 5 |
| contains itemBulletParam | 44 | 4 |
| contains itemTechParam | 28 | 4 |
| contains itemSkillParam | 52 | 4 |
| itemEnemyDrop or itemObjectDrop with xnr/snr suffix | 8 | 4 |

The four outer IDs with itemCommonInfo.xnr are `2c410f933a3857f5807e1c0425e5880d`, `6f98632e353c73917956e3a63432b640`, `aa243ddcea3dab2a7246ceb74dd12da0`, `c350fa9e8747437372770fde752308a5`; each has both drop families, weapon/skill/bullet/tech files and unit/suit/parts data. Price candidate `96d3bd8eaff07aa281e0f46548fd0c85` has item00ValueData.nbl_ext/item00ValueData.xnr. The four cohorts are not assigned executable versions. Acquire a coherent set with its matching text/animation/effect resources, then cross-check IDs and native consumers rather than using cross-version numeric coincidences. The [mission resource reference](MISSION-RESOURCE-LAYOUTS.md) covers encounter placements, distinct from drop records.

### Verified complete item filename cohorts

Using the pinned gzip index (SHA-256 49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254), collected the case-folded leaf names beginning with item in each of the four outer IDs above. The four sets have exactly **91 distinct filenames each, 91 in the intersection and 91 in the union**. The two smaller archives have 92 total paths; the other two have 532 and 531. This is name-set equality, not payload equality or proof of matching versions.

- 27 weapon parameter files, numeric suffixes 01..27; 13 skill parameter and 13 skill effect files, each suffix 01..13, with identical suffix/name text following the respective prefixes (including the literal 09Saver spelling).
- 11 bullet parameter files, suffixes 14..23 and 27MagAt. Seven tech parameter files, 01Fire through 06Dark plus 11EnemyB. Tech numbering is a different domain from weapon numbering; do not join those numerical suffixes automatically.
- 20 additional singletons: itemBoardParam, itemBulletCommon, itemCombinationParam, itemCommonInfo, itemCommonParam, itemConsumeParam, itemEnemyDrop, itemExplaneIndex, itemLineUnitParam, itemObjectDrop, itemPartsParam, itemRefineParam, itemShieldParam, itemShopList, itemSkillEffMaterial, itemSuitParam, itemTechList, itemTrapParam, itemWeaponEquipData and itemWeaponList (all .xnr).

The skill-effect family and those singletons provide concrete missing-resource targets for linking attacks to authored visual effects, shop/crafting and item-use consumers. Numeric filename alignment is only an acquisition lead. The index does not decode those missing parameter families. Keep original IDs, versions and byte identities separate until actual payloads are obtained. No item assets or old editor code imported.

### Named model, effect, shop and item-description archives

The recovered [AOTI identity manifest](../../docs/research/archive-aoti-resource-identities.tsv) identifies aa243ddcea3dab2a7246ceb74dd12da0 as ga_ItemParam.nbl (92 indexed XNR paths), and c350fa9e8747437372770fde752308a5 as ga_tbl.nbl (531 paths). Both have the 91-item filename set above. The other two cohorts remain unassigned versions. The earlier price candidate 96d3bd8eaff07aa281e0f46548fd0c85 is specifically xf_ItemShopData.afs, not an isolated price archive.

Fresh joins on the pinned Archive Explorer index:

- **xf_ItemWeaponAll.afs** (0b8b4c35574ea43946337072e5b1483a): 5,598 paths in 795 directories matching IW_<class>_<manufacturer>_<model>.nbl_ext. All 795 have a matching _filelist.rel and at least one XNA, XNJ, XNT and XVR. Class-number families 01..28 all occur, with 10–48 directories each; the itemWeaponParam suffix family only spans 01..27. This is a reason to preserve the distinct class/model/parameter domains rather than assume complete one-to-one numeric indexing. Total paths: 795 REL, 992 XNA, 1,020 XNJ, 1,126 XNT, 1,353 XVR, 124 DAT, 160 XNM, 28 XNV. Some weapon groups include authored effect/motion resources; actual DAT signatures and animation references remain unverified.
- **xf_ItemTechAll.afs** (b9c99662069003d59804b8cfbd754af7): 1,746 paths in 234 directories; 373 DAT, 524 XNT, 395 XVR, 93 XNA, 170 XNJ, 96 XNM, 95 XNV. Every directory contains DAT and XNT, 26 contain only those two extensions; multiple technic stems have five numbered variants (e.g. deband_L, sifuta_L, megid_L, zonde_L). These are concrete authored-effect acquisition leads, not proof of a particular native technic tier or YPD type.
- **xf_ItemShopData.afs** (96d3bd8eaff07aa281e0f46548fd0c85): 158 XNR paths in 15 directories. The two singletons are item00ValueData.xnr and itemWeaponRefineSetting.xnr; the remaining 13 groups each contain 01.xnr..12.xnr. Directory prefixes are _00Weapon, _01Shield, _02Medicine, _03Disk, _04ButickM, _05ButickF, _06PartsM, _07PartsF, _08Material, _09Board, _10Misc, _11Unit, _12Dungeon. Retain the observed spelling and separate shop group from entry numbering. No decoding of these 156 shop records or runtime price/refinement formula yet.
- **xf_ItemExplaneTex_AE/F/G/J.afs** (83b9e94e2640337ed9f1add1b71c1869, 96ce287dd212c0ca4909e527c43d1cca, 4eb12758cfea52c1432aa0a72c466117, 27eb402bc663b8d370912ecacca1ef7c): 4,285 paths each; one atk.k per numbered locale directory. Removing only the locale suffix yields exactly the same 4,285 paths in all four. The J filename is not marked literal in the archived offline manifest. No .k payload was checked, so neither its content encoding nor a numeric directory-to-item-instance mapping is established. Use this as a matched localization acquisition target, not a text replacement specification.

No old missing-startup assumptions, proprietary asset data, or generic runtime mapping imported. See the [resource lifecycle identity note](../../docs/research/archive-native-resource-lifecycle.md#recovered-named-aoti-archive-identities) for manifest provenance.


### Shared drop models, starting inventory and shop UI

The restored [AOTI archive identity manifest](../../docs/research/archive-aoti-resource-identities.tsv) and original index identify de_ItemPack.nbl as exactly itemPartsParam.xnr, itemSuitParam.xnr and playerItemPack.xnr. The first two overlap known item-parameter filenames in other archives; no payload comparison establishes interchangeability. playerItemPack is a distinct authored inventory lead, not a decoded item list or starting-equipment rule. The APC-specific Item_aNN/Item_pNN counterparts are in [ga_apc_itempack.nbl](../../docs/research/archive-quest-actor-resource-topology.md#named-apc-character-inventory-parameter-and-dialogue-cohorts).

ga_CommonModel.nbl contains only Cylinder_model.xnj, NullModel.xnj and Sphere_model.xnj. By contrast ga_CommonModelSu.nbl has 125 indexed members, including 29 ob_xxx_drop-prefixed XNJ names, each with a same-stem XNT. The names cover clothing/parts, consumable/skill items, meseta, shield, traps, weapon, present, material/ore/organism/parts/photon/recipe and highrank variants. The same archive contains status-change effects (eff_change_flarelight, eff_st_change_all, eff_th_state_ice families), barrier and bullet-model references. These are authored shared visual resource leads, not decoded drop probabilities or an item-ID to model table.

xf_shop_window.nbl contains exactly shop_window.rel. Keep it distinct from xf_ItemShopData.afs and native menu ownership. The data schema and runtime shop selection are still open. All of these claims concern matched indexed filenames; [the verifier](verify_named_actor_index.py) checks the named joins without reading original model, item or UI bytes.
