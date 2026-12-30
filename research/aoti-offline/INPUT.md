# Native joystick and action-state ownership

Original AOTI offline only. Researcher labels, not recovered function symbols. The actual COM objects are obtained from DirectInput at runtime; the external SDK slot identities are separate from game RTTI slots. See [input-com-slots.tsv](input-com-slots.tsv), [symbols](symbols.tsv), [calls](calls.tsv), [fields](fields.tsv), and [D02 implementation](../../docs/agents/track-d/D02.md).

## Native call graph and lifetime

Enumeration is a class-4 attached-only call at 0x777C6F; stdcall callback 0x7781B0 passes the instance GUID by value to cdecl 0x778210. Up to two logical native slots, 0x84-byte stride at 0xA712F8, are initialized by 0x778150. Format is DIJOYSTATE2, 272 bytes, descriptor 0x86C53C. Cooperative flags 5 (exclusive foreground), caps size 44, two axis enum passes, and autocenter property are native. Optional effect reference at +0x30 is acquired only if the second enum reports actuator flags (bit 0). Release 0x7780D0 releases effect first, unacquires device, releases device, reinitializes slot, and clears action state. Two slots do not prove two-player gameplay.

At 0x7784A7 the RANGE operation uses slot 5 GetProperty, DIPH_BYID. The supplied DIPROPRANGE has min/max prefilled -1000/+1000 but receives the actual device range. Nonzero HRESULT stops enumeration. GUID comparisons identify X/Y/Z/Rx/Ry/Rz/slider. Per-slot range table at 0xA71260 has 0x40 stride, max then min per axis; X/Y additionally at slot +0x6C/+0x70 and +0x74/+0x78. Slider range duplicated into both slider indexes. This supersedes the earlier handoff/D01 description of a SetProperty range request.

Update 0x777CB0 polls the device. 0x8007001E and 0x8007000C enter the Acquire retry path; the native loop repeats only on 0x8007001E. A successful state read clears current action mask and decodes POV0 and 28 button bytes. Each active button ORs a native mapping DWORD from 0xA71448 + slot*0x70 + button*4. State at 0xA71400 + slot*0x24 contains current/complement/press/release, primary XY and secondary XY and enabled bit. Primary X/Y call 0x7786B0 directly with recorded ranges. Secondary selection 0x7788C0 accepts signed one-based index, fetches that range and DWORD of DIJOYSTATE2, negates value for negative selector, normalizes using the same native function. Zero selector returns zero. Native central dead zone is 25%. Preserve the game binding tables.

### Archived POV decoding detail

The supplied original handoff's docs/pad-handling.md records the early offline disassembly at 0x777DD3 onward: low 16 bits of POV0, 0xFFFF centered sentinel, integer division by 100 before angle range tests. The report describes inclusive ranges: up 0..45 or 315..359 degrees -> 0x10000000, right 45..135 -> 0x80000000, down 135..225 -> 0x20000000, left 225..315 -> 0x40000000. Shared endpoints permit two directions. Original test output POV=0x1194 is 4500 hundredths of a degree (45 degrees), not 4500 degrees as written in the old test note. This is historical source evidence; no fresh native instruction check of boundary inclusivity or unusual POV values in this recovery pass. The earlier note's DIJOYSTATE label is superseded by the verified 272-byte DIJOYSTATE2 format above. Native binding builder behavior and physical input timing remain governed by the current verified references. Do not reinstate the earlier synthetic DirectInput device implementation.

## Evidence and limitations

SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32; 14 direct edges and 16 indirect COM slot encodings verified against supplied PE. 16 additional read-only guards (343 bytes) are separately tracked in [input-modern-aoti-offline.json](../../evidence/input-modern-aoti-offline.json). No new native write sites. Static disassembly does not establish Windows device behavior, controller calibration, force-feedback behavior, or scheduler interactions. Keyboard/mouse capture and full native input initialization outside this joystick path remain separate research.

## D03 slider safety

The settings table exposes selectors 7 and 8 for sliders. Native 0x7788F0–0x778947 indexes the per-axis range and state directly, then 0x7786DD divides by (max-min). The slider GUID at 0x86C7DC is recognized by 0x7785F6–0x77860E; 0x778642–0x77865F duplicates its range for both slider selectors. The virtual device now enumerates eight absolute axes, including two centered sliders, and returns valid ranges for both. Triggers remain digital button bindings; no fake camera motion from trigger pressure. D03 also retains Track E's max-two-slots guard.

---

# Mouse input, screen conversion and native pointing

Reference: original AOTI offline PE, SHA-256 `97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32`. Preferred-image VAs. Static disassembly and RTTI; no runtime observation in this pass. Names except RTTI are analyst labels.

## Device state and coordinate domains

The mouse wrapper has vtable 0x859E9C (class name unknown), allocated size 0x1C by 0x762DF0. Constructor 0x761D70 installs its vtable and constructs the DirectInput holder at +8. Poll 0x761F90 uses ECX=this, two stack output pointers (presence and 24-byte state), RET 8. ClientToScreen at 0x761FBA records the desktop origin of the client, GetClientRect at 0x761FEF records client dimensions. 0x76201E calls 0x775290, which reads a 20-byte DIMOUSESTATE2 via the device COM interface and has an Acquire retry. The poll packs the high bits of eight buttons, records relative X/Y/wheel, and calls 0x762500 to subtract the client origin from GetCursorPos. Client membership is half-open; the result is retained in wrapper +4. The absent-device path clears the first 16 bytes of the sample; it does not establish new absolute coordinates.

The polled pointer is 0xA6C7CC; creation 0x760BD3, update 0x760D0A. State globals start at 0xA6C874 (presence byte at 0xA6C870), with relative axes +4/+8/+0xC and absolute client coordinates +0x10/+0x14. Adjacent press/release masks at 0xA6C88C/0xA6C890 derive from old/new held masks. The pointing interface uses separate pointer 0xA6C9A8; do not assume pointer identity. 0x763250 returns client coordinates after presence and inside-client checks. 0x7632B0 calls it then uses virtual +8 (0x762190). That conversion is **client pixels to physical engine screen pixels**, using signed integer multiply and divide with the native screen-size wrapper 0x753BD0 and client dimensions. It has no UI ScalePercent semantics. 0x762240 is the opposite conversion. Warp 0x762100 writes native position then calls SetCursorPos. Retain the native conversion even if the presentation and client size differ.

## Native pointing task

RTTI TPointingDeviceEx has primary vtable 0x8B4A64. Only +0 destructor 0x548A20 is confirmed; following data at 0x8B4A68 is a float, not a method. Allocator 0x548470 initializes 0x24 bytes and global 0xD5DECC. Frame caller 0x4776BA invokes 0x5484C0, which checks pointing/device presence and client membership before two distinct branches:

```text
0x5484C0
  0x5487D0  world ray update (EBX pointing object, stack mouse, RET 4)
    0x7632B0  game-screen position
    0x548520  camera projection/unprojection helper
    0x489140 / 0x489200  camera vector helpers
  0x548680  rectangle dispatch (EAX mouse, EDI pointing object, RET)
    0x548750  event mask
    0x7632B0  game-screen position
    0x548AA0  event list / continuous list
    0x548BF0  prune removed nodes
```

World vectors live at +4 and +0x10; 0x5485B0 and 0x5485F0 copy them to EDI if available, AL success. Direct world consumers at 0x52DF33 and 0x52DF44 establish that changing 0x7632B0 globally would also change world picking.

## Rectangle dispatch contract

Object +0x1C points to the event list, +0x20 to continuous list. The event mask helper maps press/release of button bits 1,2,4 to mask bits 2/4,8/16,32/64; wheel positive/negative to 0x80/0x100. 0x548AA0 takes EAX=head and five stack arguments (event mask, list kind, pointing object, X/Y coordinate words), RET 0x14. The entry rectangle is signed integer and half-open (left <= x < right, top <= y < bottom), with exact compare sites 0x548AD4..0x548AFB. See field table for offsets.

List kind 0 invokes matching event codes 1..8; kind 1 invokes code 0. A callback receives a pointer to a temporary five-word record, caller cleans stack, AL marks handled. A handled event suppresses traversal to the next node; the event-bit loop can still invoke additional event codes for the same node. Bit 0 of node flags means skip/remove; bit 1 is set while callback active and cleared afterwards. Null callback terminates traversal. 0x548BF0 recursively prunes removed nodes except active nodes; caller handles the list head. The temporary rectangle copy includes the list kind. Preserve these lifetimes and ordering if adding owner-specific transforms.

## Registration is not established

A raw little-endian literal scan of the file-backed image for 0xD5DECC yielded 11 occurrences, all in initialization, cleanup, update or world-consumer contexts (0x477289, 0x477298, 0x52DF22, 0x548471, 0x5484A9, 0x5484B4, 0x5484C1, 0x5484E7, 0x5484F4, 0x54850B, 0x548A37; addresses refer to operand bytes). The lists start empty. No insertion/registration owner or active UI rectangle has been established. A literal scan is not exhaustive pointer-alias analysis; indirect writes and other UI hit paths remain possible. No assertion that these lists are used in a given menu. Track A must establish actual registration/ownership or another hit path before patching. Keep native row-index navigation and Track D raw-device input unchanged.

## Verification

`python research/aoti-offline/verify_input_subtitle.py /path/to/PsuIlluminusOff.exe` checks the supplemental call and slot tables, exact original half-open comparisons and signed division instructions. It checks the executable fingerprint before reading. No injected changes or Windows run.

## D04 — direct action-state boundary

Direct CALL sites 0x773279 -> 0x777BF0 (initialization), 0x7733B9 -> 0x777CB0 (update), 0x77330C -> 0x777C80 (shutdown) each have one direct call in the file-backed .text byte scan, confirmed as decoded calls. No indirect-call exhaustiveness claim. All three callees are no-argument cdecl; callers do not consume return values. 0x7733E2 calls state accessor 0x778020 (index, 0x24 stride, base 0xA71400); 0x7733F0 tests flags bit 0. Present slots go through 0x773450, then analog 0x773480 and button 0x7734F0. Both Y components are negated downstream; publish raw SDL Y (positive down). The held mask is translated by the table at 0x85A188; higher-level processing derives its own edges. For disconnect publish a neutral enabled tick before dropping presence. This is a proposed compatibility policy, not a runtime-proven requirement.

At 0x778790 the original binding builder gets config +0x648, walks 20 DWORDs and mask table 0x85A4C0, and subtracts one from nonzero native button indices. INI reader at 0x758AFB..0x758CA0 stores BUTTON_A through BUTTON_L consecutively at 0xA6B100..0xA6B13C. Action masks (same order): 1,2,4,8,0x10,0x20,0x100,0x200,0x400,0x800,0x40,0x80,0x10000000,0x80000000,0x20000000,0x40000000. Default east confirm / south cancel follows the native settings schema. Native rumble start/stop 0x778960/0x778A90 check the device pointer at slot +0x2C before COM access; direct mode leaves original device records empty and does not implement vibration. Native window 0xA6C76C is used by original cooperative setup at 0x778283. Focus is sampled at native input ticks. See evidence/input-direct-aoti-offline.json and docs/agents/track-d/D04.md.

## D07 — original force feedback and SDL vibration translation

Static reference: pinned AOTI offline. Wrapper 0x7735B0 is thiscall with (slot, intensity), multiplies the second argument by 100 at 0x7735BA and passes two stack arguments to cdecl 0x778960 via CALL 0x7735C2; caller adds 8 and returns true with RET 8. Wrapper 0x7735E0 is thiscall with slot; CALL 0x7735EB invokes cdecl 0x778A90, caller adds 4 and returns true with RET 4. The decoded direct call scan finds one call to each low-level routine. Higher-level virtual dispatch and gameplay scheduling remain original and are not claimed exhaustively mapped.

0x778210 builds DIEFFECT at slot +0x34, with GUID_ConstantForce (13541c20-8e33-11d0-9ad0-00a0c9a06e35 at 0x86C78C), duration 0xffffffff at +0x3C, gain 10000 at +0x44, type-specific data size 4 at +0x60. Slot +0x2C is device, +0x30 effect, +0x7C actuator-axis count, +0x80 active byte. Start 0x778960 checks device, axes, effect and inactive byte; copies signed magnitude into DICONSTANTFORCE at 0x7789B0, calls IDirectInputEffect::SetParameters (slot 6, 0x778A3C), then Start (slot 7, 0x778A6A) once with DIES_SOLO, sets active only on success. Repeated starts while active are ignored. Stop 0x778A90 checks the same prerequisites and active byte, clears it, calls Stop (slot 8, 0x778AE8). No independent low/high frequencies, envelopes or duration are supplied by this boundary. D07 preserves the game-controlled start/stop semantics while approximating signed directional force as equal unsigned SDL low/high rumble magnitudes. The 250 ms renewable lease is an intentional safety policy, not an original duration. Original functions stay intact for native fallback. Evidence: input-direct-aoti-offline.json and docs/agents/track-d/D07.md.

## D11 — overlay interaction through the existing input owner

Rechecked the pinned offline executable (SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). Mouse poll helper 0x775290 initializes all five DWORDs of its 20-byte output from 0x85A33C..0x85A34C and passes size 0x14 at 0x7752D4, COM GetDeviceState slot 9 at 0x7752E3, with result checked at 0x7752E9. Existing checked mouse CALL replacement at 0x7752D6 and size guard 0x7752D0 remain unchanged. Only successful 20-byte results are masked; HRESULT and native Acquire retry remain intact. Original wrapper computes absolute client coordinates separately, so this does not suppress hover/absolute position, keyboard or alternate Win32 mouse paths. SDL direct joystick action-state capture reuses the neutral/focus rearm policy; legacy DirectInput joystick fallback remains unchanged. No new patch sites or COM ownership.

D12 removes the provisional overlay gate from SDL action-state and force-feedback paths entirely. The mouse sample hook remains the only capture boundary, with item-specific pointer intent; original game controller focus and disconnect policies remain unchanged.


## D17 — native joystick slots and logical input consumers

Pinned offline executable, SHA-256 as above. Native 0x7733B0 iterates 0..3 but skips indices >=2; 0x7733E2 reads indexed state via 0x778020; 0x773401/0x77340F set presence and enable for the same slot, then 0x77341F dispatches the state. Source records at 0xA6B3DC have 0x11C stride, auxiliary records at 0xA6B84C have 0x84 stride, and 0x75A790 produces independent logical input records at 0xA6BA60 with 0xC0 stride for four indices. These are not evidence of four joysticks or multiple local players. Indexed cdecl getters 0x75A540/0x75A570 read button fields +4/+8, and 0x75A620 reads indexed analog data. Both joystick slots reach the logical layer without combining them here.

Decoded disassembly: 218 direct calls to six indexed getters (0x75A540, 0x75A570, 0x75A5A0, 0x75A5F0, 0x75A620, 0x75A690); some literal zero callers (e.g. 0x46A697), many dynamic index sources. There are 205 literal 0xD5D0C8 references in file-backed .text, observed as direct loads, and 25 literal 0x969EAC references. The latter has file-backed initial value 1, one observed direct assignment at 0x48A451 from object +0x44, and button/analog query paths including 0x48FB66 and 0x48FCF4. Neither the initializer nor the literal census proves that slot 1 is used by ordinary gameplay: object identity, indirect writes and live selectors are unresolved. No claim of local multiplayer. Do not remove or alias native slot 1 solely from single-player gameplay semantics. A single active physical controller with neutral failover may eventually be desirable, once index routing is established. Verify 14 byte spans and the two literal census counts with `python research/aoti-offline/verify_controller_slots.py PsuIlluminusOff.exe`. See [consumer table](controller-slot-consumers.tsv); no patches or runtime probes are installed.

D17 implementation correction: SDL_UpdateGamepads precedes focus sampling and rumble lease policy. Stop/cancel uses the still-owned old handle before slot refresh can close or reassign it. The legacy combined poll wrapper remains. Mocked transport test reproduces stale renewal on the pre-fix source and passes the corrected source, including surviving device lease, same-tick replacement, neutral rearm, focus transition during update and one SDL update per tick. This does not guarantee physical motor shutdown on failed drivers.


## D18 — second pad and native debug camera

The D17 selector 0x969EAC is specifically the native debug-camera pad index. Its file-backed initializer is 1. All 25 literal references are in the debug-camera methods (24 reads) and the assignment at 0x48A451, which copies the owner object's +0x44 field after successful initialization. No assertion about a live value of that field.

Original MSVC RTTI identities (not analyst names):

| Class | vtable | complete-object locator |
|---|---:|---:|
| TDebugCameraAllCtrl | 0x8ACE1C | 0x912030 |
| TDebugCameraMouseCtrl | 0x8ACE58 | 0x91207C |
| TDebugCameraPadCtrl | 0x8ACE94 | 0x9120C8 |
| TDebugCameraKeyBoardCtrl | 0x8ACED0 | 0x912114 |
| TDebugCameraControler | 0x8ACDE0 | 0x912000 |

0x48A370 creates a camera object (+0x20), associated object (+0x24), and 0x1C-byte combined controller (+0x28) via 0x48EEF0. The combined object allocates keyboard, gamepad and mouse implementations at +0x10/+0x14/+0x18 respectively. 0x48F060 loops over the three children, calling vtable +0 and returning true on the first true result. The pad vtable has 13 recorded entries; +0 0x48FB60 reads held buttons via 0x75A540 using 0x969EAC, +4 0x48FB80 reads the other button field via 0x75A570, +0x1C 0x48FCE0 and +0x28 0x48FE10 query analog channels 0 and 1 respectively via 0x75A620. These are genuine separate camera-input paths, not gameplay multiplayer.

The candidate debug-camera owner pointer 0xD5CF68 is in the PE's zero-fill tail (section 0x92F000, raw size 0x81000, virtual size 0x568000). A scan across every file-backed section yields exactly 14 literal operand references, all decoded MOV loads, no literal stores or address-taking. At 0x499F8E a null owner bypasses the call at 0x499F98 to 0x48A370; 0x48FF72 also checks owner before camera mutation. Neighboring globals 0xD5CF60/64/6C do have direct writes, so do not conflate these camera systems. Strong evidence the retail debug camera is dormant, not proof against indirect initialization or external modification. No public activation shortcut has been established. D17's broader 218-call indexed-getter census does not establish all indirect/indexed consumers; no literal immediate 1 immediately before the one-index getter calls was found in the decoded direct-call scan. This is not an exhaustive argument dataflow analysis.

Conclusion: the second controller has a documented native development purpose (debug camera defaults to index 1); ordinary retail gameplay use remains unproven and likely absent. Preserve both native records until runtime/consumer acceptance supports simplifying default physical attachment; do not alias the primary controller onto slot 1 or force debug initialization. If a restored debug camera is desired, treat it as its own deliberate opt-in feature. Read-only verifier `python research/aoti-offline/verify_debug_camera.py PsuIlluminusOff.exe` passes five RTTI identities, all 13 pad vtable slots, 13 instruction/data spans, owner zero-fill and all 14 literal loads on the pinned original SHA-256. No binary changes, executable hooks, settings, or runtime claims.


## D19 — retail pair queries and indirect selector initialization

Refines D18's tentative single-physical-controller proposal. Generic native routing supports four logical selectors, but this is not evidence that retail UI selects controller two. Keep both native records; no attachment policy change in this research increment.

The 205 literal references to 0xD5D0C8 in .text are all MOV loads, including 19 register-relative loads. This is a four-record table selector field, not simply an immutable primary global. 0x4BB1A0 calls 0x4BB480, which initializes four 0x1EC-byte records. EAX starts at 0xD5D294, EDX at zero, EBX at four. At 0x4BB4A0 it stores EDX into [EAX-0x1CC], then initializes adjacent binding data, increments EDX and adds 0x1EC to EAX. Thus native selectors at 0xD5D0C8, 0xD5D2B4, 0xD5D4A0, 0xD5D68C become 0, 1, 2, 3 respectively (all zero-filled at PE load). This is a concrete indirect write missed by literal-address scans. The two literal references to 0xD5D2B4 are end comparisons in mouse lookup loops, not evidence of a direct selector store.

0x4BB2A0 calls 0x4BB370 with EAX=0 then EAX=1 if the first returns false. 0x4BB2D0 similarly tests 2 then 3. These EAX values select actions within the wrapper; the input-record index is passed through EBX (incoming EAX copied at 0x4BB2A3/0x4BB2D3), NOT the EAX values 0/1 or 2/3 passed to 0x4BB370. **Important distinction:** 0x4BB370 copies EAX into ESI, then EDI, and copies EBX to EDX at 0x4BB383 before calling 0x4BB940. Therefore the pair helpers query two action indices on the SAME selected input record, not two controllers. This contradicts the preliminary interpretation of the pair helpers. All 23 decoded direct caller sites explicitly clear incoming EAX with XOR EAX,EAX immediately before the call or with only register-unrelated MOV/OR instructions intervening. Thus all these direct callers select record 0. Do not claim they are second-controller consumers. The non-camera UI classes are genuine callers of the action-pair helper, not proven slot-1 consumers.

Decoded direct call sites: 11 to 0x4BB2A0 (5740A1,57C96F,5914F1,5AA498,5B8CC3,5FCAB0,5FCB9C,64E0BD,66DC52,66E89C,6ABDB4) and 12 to 0x4BB2D0 (4713E0,569471,5740F2,57C97E,59152A,598BA1,5AA771,5B8CB5,5CA788,66DC63,66E8AD,6ABDF6). Original RTTI virtual +4 owners: TWindowMsgManager 0x57C900, TStatusDispMission 0x5B8C80, TLobbyCounterManager 0x6AB8F0 and TOptionCtrl 0x4713C0. 0x4BB940 uses EDX as record index (scaled by 0x1EC), resolves the logical controller, maps EDI to a button bit, then calls 0x75A570. At 0x46E830 a literal 1 is the analog channel (fourth argument), not the controller (third argument EBX=0).

D19 conclusion: index 1 is a real native routing possibility through generic indexed consumers. No ordinary gameplay use of index 1 established by the pair-helper calls; debug camera remains the concrete known slot-1 default. Preserve both native records and current attachments until dynamic selector provenance is complete. No runtime edits this pass. Read-only verifier `python research/aoti-offline/verify_controller_routing.py PsuIlluminusOff.exe` passed against the pinned original: 4 RTTI owners, 14 native byte spans, 23 decoded pair-call edges, 4 zero-fill selector fields and 205 literal loads (19 indexed). It verifies byte evidence rather than claiming runtime execution or exhaustive indirect analysis.


## D21 — controller fusion (supersedes unmerged D20)

Maintainer direction: one logical gameplay controller, not one exclusively selected physical controller. Every successfully opened mapped SDL device contributes to native record zero. Dynamic per-device nodes own SDL handles, identity-resolved profiles, button masks, neutral-rearm state and samples. Existing two-record native ABI and checked call sites unchanged; record one remains absent/neutral. No settings or new SDL exports. Legacy virtual transport and original native fallback unchanged.

Map each device independently; OR the held masks; choose the strongest complete movement and camera vectors independently (squared length after calibration; stable attachment-order tie). Derive edges once from the aggregate. Disconnect of one contributor cannot release a button held by another. Last-device disappearance yields one present-neutral delivery then absent. All physical buttons are sampled before rearm; armed devices query only bound buttons, six axes; unfocused samples suppress queries and rearm independently. Enumerate every 250 ms, immediately on disconnect, never allocate per steady poll; arbitrary mapped-device count subject to allocation/open success. Duplicate instance IDs ignored. No physical/virtual deduplication beyond SDL instance IDs.

Rumble follows latest meaningful activity (new mapped button press or >0.05 normalized stick-vector change, nonzero destination); same-tick tie uses stable attachment order; fallback first armed connected device when recent no longer available. A lease stays on its original device until stop/failure/focus loss/disconnect, no transfer or broadcasting, and individual strength applies. This is a deliberate approximation of native constant force and is not Windows-tested. Unused but live devices with drift beyond their configured deadzone can still contribute by design.

Actual direct owner + mock SDL/profile regression ca_fusion: ASan/UBSan pass 10,000 randomized full-read comparisons with three simultaneous contributors; overlapping holds, complete vectors, distinct movement/camera, profile strength/mapping, allocation/open failure, duplicate ID, focus, pending disconnect before lease renewal, expiry/stop, final release, native fallback, cleanup and wrap. Previous two-independent-logical-slot direct tests are superseded by fusion tests; existing legacy slot tests remain. ca_lifecycle now exercises actual transport declarations and profile parser with fusion. Full gate, x86 link and real Windows acceptance pending. D20 exclusive attachment is abandoned; D19 evidence retained.


## D22 — preserve fusion vibration recency across device removal

D21 kept just one recent-device pointer: when that device disconnected, the next rumble event selected the first attached armed pad, even if a different surviving device had been used more recently. D21 also compared each analog vector only to its preceding poll, so deliberate slow movement below the per-poll 0.05 threshold never qualified.

Record a 64-bit input-tick activity epoch per device, independent of attachment order. For a new native slot-zero rumble command select the connected, armed contributor with greatest epoch; equal epochs (or all never-used) resolve by stable attachment order. Record all same-tick activities, not just the winner. Epoch resets on initialization. Analog motion is compared with its last meaningful calibrated vector per stick; >0.05 normalized distance updates the anchor. Neutral resets its anchor without counting as activity; no activity on release alone. A device with vibration strength zero still suppresses its own vibration rather than rerouting to another device. Existing active lease remains on original recipient; no migration or replay on focus loss/removal. Digital and analog fusion are unchanged.

ASan/UBSan ca_fusion regression fails on D21 at most-recent-survivor assertion; D22 passes three-device history, slow subthreshold stick increments, release/jitter, simultaneous tie, retained lease and cleanup, plus all previous 10,000 full-read comparisons. Isolated i686 clang-cl object compiled against existing mock transport/profile declarations. Actual tested direct owner blob 2b6c6a28 and regression 8017d10e; full actual-profile lifecycle suite, combined x86 link and physical Windows acceptance remain outstanding. No new hooks, settings, dependencies or native ABI changes.


## D24 — reject stale handles during discovery

D21 fusion is already integrated on main. D22 recency and D23 gate evidence remain unique to #77. Reconcile those changes on current main 2b399339 without reapplying integrated work.

An SDL enumeration/open sequence may race physical disconnection. The direct owner now checks the returned handle with the existing SDL_GamepadConnected export before profile resolution, list insertion or sampling. An already disconnected handle is closed and its node freed; duplicate IDs still get one attempt per scan, and retry remains at the existing 250 ms interval. This prevents phantom presence, input queries against a known-disconnected device and rapid reopen loops. A later physical attachment independently rearms. No claim of an atomic guarantee against all future disconnections.

Extended ca_fusion test: mock open returns non-null and marks its device disconnected; D22 fails the no-phantom-presence assertion (exit 134), corrected owner passes. Check zero axis/button reads, exactly one close/open attempt, duplicate list entry, no early retry, held-button neutral rearm on successful retry, failed list with surviving held action and final removal. All six ASan/UBSan host tests and all three real-source i686 COFF compilation targets rerun PASS, including ca_lifecycle with actual profile/INI parser and 10,000 fusion-reference comparisons. Tested source blobs 24076078314f0a7f16ca8a86606236533eebb26a (owner) and d5ff406ced2ede916bb9d23d2f74ce27ba9dd327 (test). No new hooks, settings, exports or dependencies; D23 native signature and fixture package results unchanged. Combined proxy/settings link, mapped-plan integration and Windows hardware remain Track E gates.
