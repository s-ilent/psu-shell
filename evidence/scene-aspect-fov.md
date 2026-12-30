# Ordinary scene aspect and vertical FOV

Base 7614029. User approved aspect-correct perspective and user FOV adjustment. New [Graphics] FOVPercent 75..150, default 100, restart required, independent of UI scaling. Non-rounded admitted custom resolution triggers aspect correction independently of FOV; verify actual native globals match requested raster before aspect correction. Native rounded widescreen/stock modes retain original aspect. Aspect policy multiplies authored aspect by physical W/H divided by native configured base (4:3 or 16:9), preserving authored variation. FOV applies to native vertical angle (65536 units/revolution) with nearest-unit rounding, boosts capped at approximately 160 degrees unless the original is already wider. Reductions still possible. No native parameter mutation, no accumulating zoom or replacing scene animation. The native projection builder writes the existing cache and derived outputs; no post-GPU edit. For admitted identity normalized transforms recalculate conservative frustum corner cone from adjusted diagonal, avoiding native linear-angle approximation overflow. Other culling paths remain native. No UI-scale dependence.

## Owner and lifetime receipts

Offline TCameraTaskPlay factory 48A4D0 calls 48FFE0 at 48A4F3, derived TJointCamera primary table 8ACF3C installed at 49008F; task+24 stores wrapper. Plain scripted TCamera global D5D034 published by 4A900B..4A9039, slot zero registration at 4A901D and publish at 4A9022. Match core vtable 8ACB9C, traverse native slot-zero list (wrapper+4 core,+8 next,+C slot), accept exact TJointCamera or exact global scripted TCamera (table 8ACB94), and require native normalized translation zero and scales one. Plain previews, radar slot7, vehicle/special camera types and unknown owners remain unchanged. Cutscenes using the identified scripted camera also receive proportional FOV adjustment. No persistent native pointer cache.

Native rebuild 489B37 receives EBX core, ESI +120 normalized block, EDI +E8 48-byte authored parameter block and three stack outputs +90/+118/+11C. Call adapter supplies a temporary copy and returns with original EDI/stack. Builder 489720 uses native D3DX FOV and preserves other parameters. Native clone 488A50 copies the cached matrices and parameters; tail MOV at 488BB4 EAX destination EBX source EDX dirty. Preserve original dirty assignment and restore native projection on a copy from the admitted owner when valid; mark projection dirty so a new owner is classified on native refresh. Native publish 48855E uses ESI slot and EBX wrapper; reproduce store and flags, set projection dirty for slot zero after publication so first subsequent refresh sees derived owner. First immediate native apply can precede refresh. No change to other slots. The optional three sites share the existing UI patch owner because radar already verifies the rebuild call span, but their activation is independent of the UI feature toggle. Also admit existing radar correction at 100% UI scale for non-rounded overrides (without requiring debug overlay). Neutral default at native/rounded modes installs no additional scene patches.

## Three-build evidence

| Role | Offline | Earlier online | PSUC |
|---|---|---|---|
| Projection call | 489B37 | 489C67 | 48CBE7 |
| Projection builder | 489720 | 489850 | 48C7D0 |
| Camera copy | 488A50 | 488B80 | 48BB00 |
| Copy tail | 488BB4 | 488CE4 | 48BC64 |
| Slot publication | 48855E | 48868E | 48B60E |
| Slot zero table | D50F30 | B564C0 | B8EAD8 |
| Scripted camera global | D5D034 | B63244 | B9CC04 |
| Joint vtable | 8ACF3C | 895C7C | 8C7A64 |

Full 364-byte copy routine identical; registration span 30 bytes and scripted creation span 46 bytes match after verifying explicit relocated operands. Native joint constructor does not have exact normalized body match in both other clients; RTTI correspondence alone is not admission. Online/PSUC runtime remains disabled for these hooks, original PSU input missing. Prior camera research in #124. Track C and B must coordinate actual scene FOV/culling, projection snapshots, render replay and visual verification. No B projection publication hook edits.

## Validation

Local GCC -O2 and Clang ASan/UBSan: 4,531,575 assertions each using exact committed header/test, 11 rasters, both native base aspects, five authored variation factors, 31 angles and all 76 supported percentages. Native input immutability, angle rounding/cap, neutral/bad parameters, matrix pixel ratios and conservative cone checked. clang-cl i686 MSVC /O2 isolated exact runtime adapter compiles; disassembly verifies cdecl stack offsets, original EDI, copy flags/register restoration and native publish compare flags. Added parser, Settings contract, optional native plan and failure tests; full mapped installer, Settings suite, complete DLL and Windows gameplay not run locally. Need actual visibility/clipping and cutscene checks, 4:3/16:10/ultrawide and 16:9 FOV at 100/120/150, camera swaps and first-person/vehicle/preview/radar exclusions. No new feature bit or separate package. Reconcile outstanding #124 pivot/safe-off changes and Settings/G formatting branches in E; preserve initial arbitrary fit already in main.

## Follow-up: independent activation and checked consumers

FOVPercent and custom scene aspect do not depend on FEATURE_UI. The shared installer admits the optional scene transaction only on the offline profile, after capability selection, even if UI=0. Stage the three original sites under FEATURE_UI as a *patch owner* so the overlapping radar dependency remains valid; do not enable unrelated UI, render, or timing hooks. Neutral native/rounded defaults still stage no scene writes. The startup profile receipt now logs scene_camera_installed and requested FOVPercent; installed means the transaction succeeded, not that an eligible camera has yet rendered. No extra feature bit or package. Full combined installer tests updated for zero other features, resolution-only, UI+resolution and neutral rollback. This is a follow-up to the existing PR, not another independent native owner.

Native consumer/lifetime correspondence, all three pinned binaries (unique matches after checking explicit absolute and rel32 operands, not runtime admission):

| Role | Offline | Online | PSUC | Compared span |
|---|---|---|---|---|
| Culling wrapper | 489540 | 489670 | 48C5F0 | 150 bytes |
| Sphere cone | 4895E0 | 489710 | 48C690 | 205 bytes |
| World projection dispatch | 4894A0 | 4895D0 | 48C550 | 71 bytes |
| Slot removal | 4885D0 | 488700 | 48B680 | 146 bytes |
| Slot refresh | 488670 | 4887A0 | 48B720 | 50 bytes |

World projection dispatch selects the requested slot, follows wrapper+4, passes core+90 cached projection to 489350, or native fallback global D50F70. The cull wrapper reads core+118/+11C sine/cosine and invokes 4895E0; the latter retains its original radius-based conservative cone test and native epsilon. Slot removal unlinks the exact wrapper before freeing the core and reapplying a remaining camera, and refresh walks each slot's +8 linked list. Offline field-camera factory callers at 46B29E and 49A018 explicitly pass slot zero. TJointCameraQuake is a separate TTask-derived class, not a TCamera subtype; leave camera shake alone. Zoom/cut-in/vehicle tasks use other ownership, including plain slot-zero wrappers (e.g. 48A3C1/48E8CC), not a blanket slot-zero admission.

Expanded native preflight from 37 to 58 guard spans (1530 distinct bytes), including complete culling wrapper/sphere and slot-list removal/refresh, plus the world-projection dispatcher span. Verify actual installer and transaction with:

    python test_scene_camera_preflight.py --exe /local/PsuIlluminusOff.exe

Local pinned mapped-image test passed under GCC -O2 and Clang ASan/UBSan: 59 verified spans including the duplicate projection call receipt, three staged/committed writes (18 bytes); 1530 preflight and 1530 commit-time individual dependency corruptions rejected; same-owner overlapping radar dependency allowed, competing owner blocked before writes; all nine injected flush/protection failures restored the complete image and simulated page protection. Exact guard and installer fingerprints, token-normalized real planner/journal source fingerprints compared to repository. No game machine code executed. No full integration harness or Windows runtime test in this batch. Earlier online and PSUC evidence remains read-only; original PSU input still missing.

Live testing follow-up: see [live FOV](live-fov.md). The saved INI remains the startup preference; prepared Testing builds can now request a session-only override at the checked native camera-manager refresh boundary.
