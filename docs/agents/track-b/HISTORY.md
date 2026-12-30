> Historical integration ledger. For current status, see [INTEGRATION.md](INTEGRATION.md). Earlier defaults and incomplete implementation claims are dated, not current guidance.

# Track B migration — B3.4 to shared v0.46

References issue #2. Do not import the independent proxy or overwrite the UI.
The initial scope is the proven 120 Hz field replay, fixed 60 Hz simulation,
camera prediction, six LOD queue snapshots and glyph-pool validation. The
original 180/240 Hz scheduler math is retained, but those rates are not enabled
in the initial shared build. Native motion/palette probes, gzip capture and
the remaining diagnostics require a separate port, not a second proxy.

Independent runtime evidence: B2.5 fixed the walking NPC flicker (maintainer
confirmed); capture 021 recorded 915 successful extra Presents and zero late
slots or extra simulation ticks, but one font guard failure. B3.3 private
fractional hierarchy passed 6/6; final palette substitution has not been tested.
These are observations of the standalone build, not of the integrated branch.

Initial helpers are from the B3.4 archive, with independent host tests and
offline signature checks. Raw captures, executables and toolchains remain local.

## First native candidate

Enable `HighFPS=1` in the existing [Features] section. The default is off;
the first candidate only requests 120 Hz. Native 60 Hz game setting required.
Dependencies: existing render lifecycle and timing lifecycle, automatically
enabled in both lean and ImGui builds. Seven new write claims; no patch to the
shared pacer, D3D9 lifecycle sites or DirectInput export.

The frame entry, camera and draw call anchors validate the original frame.
At the existing timing BEFORE_PACE notification the extra render is eligible
only after a successful original Present, single tick increment, no pending
transition, unchanged resource generation, validated queues, focus and normal
60-Hz interval. F9 turbo or a changed policy interval suppresses replay.
The extra draw uses the native scene/targets/camera/draw/post/Present functions
and original allocator reset, with font and LOD restoration in their original
consumption paths. No gameplay maintenance or animation update is explicitly
called. The native pacer still owns the interval and saved counter.
A hard restore or completion failure latches native-only mode until restart
and emits a reason to the shared log. No new keyboard shortcut in this port.

Caveats: the insertion point moved inward from B3.4's upper pacing call to the
shared timing observer. Call order and combined graphics/ImGui/font behaviour
need Windows testing. The existing UI glyph tags have not been independently
snapshot-validated. Scene replay can execute draw-side effects; do not claim
physics, animation-event, combat or input parity yet.

Tests: `python test_highfps.py /path/to/PsuIlluminusOff.exe` runs pure host
tests and static comparison of 19 native spans against the supplied executable
and existing all-feature write inventory. The mapped installer test now
exercises HighFPS in the actual feature matrix:
`python test_framework.py --exe /path/to/PsuIlluminusOff.exe`.
Check both lean and ImGui x86 builds before distributing a combined release.

Manual gate: native 60 with feature off; 120 in field with feature on; walking
NPCs and camera, dialogue/fonts, scene transitions, F9 held/released, focus
loss/regain, device reset, UI/graphics enabled. Existing 60 FPS behavior should
remain intact. No independent proxy archive is distributed from this branch.

## Follow-up: shared scheduling and LOD smoothing

PR #8 supersedes PR #7, incorporating its UI glyph provenance check and outer
field-pacing scope marker. Feature ID 8 avoids Track A's resolution ID 7.
There are now ten Track B writes (one scope marker, two LOD palette calls
added), with no duplicate pacer or Direct3D owner. The scope marker calls the
unchanged original outer pacer, and the single timing notification runs replay
only inside it. The lock hook uses the original fast successful path.

[HighFPS] RenderRate accepts 120/180/240; CameraSmoothing defaults on.
LODAnimationSmoothing defaults off, and can be opted into for Windows tests.
Both the camera and LOD matrix sampling use the scheduled fractional time.
The six LOD arrays are rearmed from the sealed original snapshot before each
additional render; all mutable animation/visibility bytes return to their
ordinary post-render values. Glyph provenance and queue identity are checked
again at the actual flush. Extra slots that miss deadlines are skipped.
A hard failure disables subsequent slots immediately. F9 remains turbo.
Shared log reports cumulative good/late/guard counts and LOD pose coverage.

The earlier sections describe the first commit, not the current feature set.
Baked LOD palette substitution uses the original B3.4 guarded, private matrix
scratch and verified cdecl calls at 549A66 and 549CF0. This is NOT the general
skeletal evaluator or arbitrary nonintegral cadence. 180/240, this port's
camera/LOD paths, compressed diagnostics and final native palette substitution
still need Windows validation (gzip and general poses are not ported yet).

### Validation of this follow-up (host and static, not game execution)

- All 33 native spans (23 branch and other dependencies plus ten native
  prologues carried forward from #7) match the supplied AOTI offline PE.
- Original B3.4 verification 77/77; 893/893 live camera pairs from the
  previous capture predict correctly with the migrated camera header.
- Migrated policy, font/LOD queue reuse and fractional LOD tests under
  ASan/UBSan pass; migrated config parsing and all 128 dependency
  combinations pass in a focused host harness.
- Exact migrated highfps.inc and all five headers copied into an isolated
  x86 MSVC-target clang-cl harness with mock shared interfaces. Compilation
  identified a split-inline-assembly label bug; corrected it and rebuilt.
  Source blob hashes matched. No additional CRT helper dependencies.
  This is not a full checkout or linked shared DLL test.
- `python verify_highfps_abi.py` is the new full-tree assembly regression
  command; `--object` can inspect the focused object. Full-tree compile,
  mapped installer (including reverse read/write dependencies) and
  Windows execution remain integration gates.
- Feature ID 8 reserved for B; A's PR #6/#10 uses 7, C's PR #9 uses 12.
  Reconcile config sections and installer registry rather than taking one
  branch's entire copy. HighFPS remains disabled by default.

### Direct NN model prediction and Track A reconciliation

Reconciled with main 5980fa2 (resolution and independent UI
scale). All previous Track A settings and installer tests retained. HighFPS
section is distinct from Display and UI. ModelSmoothing=0 is the default.
When enabled, four direct NN submission calls observe the current native
rigid matrix or skinning palette and substitute a private aligned predicted
matrix only during extra rendering. Reuse keys include model, source,
auxiliary argument, route, draw group, field root and palette count.
Repeated differing native poses, missing consecutive history, unsupported
affine matrices, discontinuities and changed replay inputs reject prediction.
Device-generation changes, tick discontinuities, focus/field exit and turbo
clear history. No writes to source matrices or animation clocks. The same
slot fraction is used for all rates. Counters distinguish rigid/palette
observed/applied/rejected. The four hooks and eight additional dependency
spans are installed only with ModelSmoothing enabled.
General model prediction is approximate, not native fractional skeletal
sampling. Deferred lists and non-direct model paths remain excluded.
The bounded history has ~6 MiB static storage; disabled mode does not touch
the history or install the four model hooks. Host tests include the original
B3.4 model-history checks under ASan/UBSan and 12 additional PE signatures.
Full mapped installer matrix and complete shared DLL build are still pending.

### Sparse native pose audit restored

[HighFPS] NativePoseAudit=1 installs the ten original motion/hierarchy
call-boundary hooks (default off). Once per 120 eligible ordinary frames,
up to two ordinary whole-model motion evaluations are privately reproduced
at the native time and time +0.25, as in B3.4. The sample is associated only
with the same model and local output before the next evaluator can reuse it.
Private hierarchy reconstruction preserves engine-modified translation,
rotation and scale groups; private final skinning-palette reconstruction
requires full unique matrix-slot coverage and no aliasing. Native callback
tracks, non-topological/special nodes and persistent workspaces are excluded.
Same-time comparisons and original-data comparisons precede accepting any
fractional result. Nothing is substituted into visible rendering.
Shared log reports three five-field totals (attempt/pass/changed components/
guard reject/mismatch), no giant binary capture needed for this gate.
The audit is independent of ModelSmoothing. It runs only when ordinary
high-FPS field replay is armed; unlike the standalone capture it does not
sample native-only fallback mode. The final palette stage remains
Windows-unvalidated. This is the bridge to eventual render-only native
skeletal sampling, not the completed sampling feature.

Validation of the model and native audit ports: original B3.4 77/77
signatures rerun; 12 additional model and 18 additional motion spans match
the offline PE. Exact model and native helper headers passed the original
B3.4 ASan/UBSan tests. The current replay and native probe modules and their
headers were reconstructed in the focused x86 harness and compiled
successfully; 22 trampoline ABI checks pass (including the conditional
flags-preserving fast paths and copied cdecl arguments for all three probes).
No additional CRT helper dependencies beyond the existing floating-point
marker. This is not a full combined DLL link or runtime test. The combined
512-case mapped installer matrix has been added but not run.
Inventory: 24 possible Track B writes, 63 verified spans; 0 write/write and 0 Track-B-read/other-write overlaps vs 396 existing/proposed claims. Reverse dependency validation is still required.

### Experimental native palette substitution

NativePoseSmoothing=1 implies NativePoseAudit and enables the two direct
palette submission hooks even when ModelSmoothing=0. Existing feature IDs,
patch addresses and maximum write count remain unchanged. For a motion unit
(EDI at 4f959b, confirmed by the original clock calculation), require two
consecutive ordinary samples of the same model and clip with a measured
0.5-unit advance. Conflicting samples invalidate that motion unit's results.
At most two eligible ordinary evaluations per frame run the private same-time
and per-slot fractional pipeline. Each of the three stages must reproduce
its original output before the fractional palettes are considered usable.
Only an ordinary draw observing the identical palette address, bytes, model
and matrix count establishes ownership; replay must additionally match its
route, auxiliary pointer, group and field root. A second producer or a
changed replay palette invalidates the cached result. Native replay-side
palette reconstruction explicitly invalidates that source. No live matrix,
clock or event substitution, only a borrowed draw argument in the direct
render calls. All storage is frame-local and aligned to 16 bytes. The
experimental path takes precedence over approximate prediction when both
are enabled and a native result is accepted; otherwise ordinary model
prediction is used only when separately enabled.

Limits: direct palette draws only, no deferred list, no special/workspace
motion, no clip-boundary crossing, no extra-render motion rewind, no
coverage promise. Sampling is capped at two attempts per frame. The
existing sparse diagnostic-only mode retains its +0.25 sampling policy.
Log counts report published palettes, matched ordinary draws, substituted
draws and replay palette rebuilds. Windows acceptance must establish actual
nonzero changed-palette substitution, zero mismatches, unchanged simulation
and adequate deadline margin, independently at each requested rate. Start
with 120 and NativePoseAudit=1/NativePoseSmoothing=0 before enabling visible
substitution. Do not claim full native animation smoothing from a host pass.

Focused host ASan/UBSan tests for clock continuity, duplicate invalidation,
same-frame draw matching, phase selection, capacity and palette alignment
passed. Reconstructed exact replay and probe source compiled in the focused
x86 harness; all 22 existing ABI checks passed. The new 1024-case mapped
installer matrix and full config integration must be rerun by Track E.
Previous E03 integrated 0221477 and passed its full build and mapped-plan
gate; those results do not validate this new revision.

### Live High FPS test page

The supplied test INI enables HighFPS and DebugOverlay; all 24 existing
Track B hooks are checked and installed whenever HighFPS is enabled.
There is no separate controls option. Ctrl+F11 opens High FPS directly
even when the overlay is hidden; further presses select the next row.
Ctrl+F12 changes the selected value. Ctrl+F10 page and Shift+F10 size
controls remain available. Rate cycles 60/120/180/240. Separate camera,
LOD animation, model prediction, native audit and native pose switches,
plus reset counters, are available immediately in-game. Native smoothing
implies effective audit without changing the explicit audit preference.
Settings are applied on the ordinary game-thread frame boundary, reset
histories and start a fresh measurement epoch. Hard failure remains latched.
No live patches, extra INI, or competing mouse/input interception.

The page reports successful Present rate (not scanout FPS), native rate,
requested rate, eligibility/warmup/fallback, completed/late/guarded slots,
LOD/model coverage, and three native audit pass/attempt/mismatch stages.
Snapshot is pointer-free with a fixed 176-byte extension. Coordinate
snapshot merge with Track E/C.

Validation of the live-controls revision: exact committed control policy,
game owner helper and replay source were checked against Git blob hashes.
ASan/UBSan control-policy test passes (including 1000 repeated held-key
observations); the real owner helper with mock services passes queued versus
committed settings, owner-thread rejection, dependency changes, reset
epochs and hard fallback preservation. Both actual x86 ABI snapshot
assertions pass (MSVC C and GNU C++ targets). Isolated Windows x86 replay
object with PSU_WITH_IMGUI and mock shared services compiles, and all 22
existing trampoline checks pass. Prior native draw and mock pipeline tests
rerun successfully. Full-tree ImGui rendering test, shared DLL build,
mapped installer and actual Windows interaction are
pending Track E integration. The installed HighFPS feature includes otherwise dormant
optional hooks, so native-only 60 mode is not identical to an unpatched
baseline for benchmarking.

### In-game test availability correction

Per maintainer request, remove LiveControls entirely. The provided test INI
sets HighFPS=1 and DebugOverlay=1; all 24 B hooks are checked and installed
whenever HighFPS is installed, irrespective of initial animation settings.
Ctrl+F11 opens the High FPS page directly from any page, even when hidden;
subsequent presses select rows. Ctrl+F12 changes the selected value.
No additional settings or restart are required to test any installed effect.
RenderRate=60 remains a session-local comparison mode, not an unpatched
baseline. Deliberate HighFPS=0 still means no Track B patches; preserve that
escape hatch for compatibility tests. Startup feature selection is not
changed on a live process. Hard restore failures remain latched.
The installer matrix now checks all 24 writes for every animation flag
combination, and the navigation test exercises direct page opening.

Focused validation of 15b0a46: revised owner and control tests pass under
ASan/UBSan; the direct-navigation helper passes the focused host test
with mocked lifecycle events. Recompiled x86 replay harness with ImGui
bridge, all 22 trampoline checks pass. The 1024-case combined mapped
matrix and full shared DLL/Windows build still require Track E.

### Actor-identified LOD world translation

The new LOD movement row is always available when HighFPS is installed.
Initial setting LODWorldSmoothing=0 does not gate installation or interaction.
The dynamic character producer at 5355FF calls 544FA0 with EDI=actor,
EBX=LOD owner, EAX=actor+194 (translation), EDX=actor+1a0 (scale), four
stack arguments, and original callee cleanup RET 16. The wrapper observes
the six child arrays before/after the ordinary producer, confirms only the
expected append(s), and ties each appended record to actor/vtable/model/root
and consecutive native-frame position history. This is deliberately not
prediction based on recycled queue ordinals across ticks.

During extra renders, the two already-owned baked palette multiply calls
borrow a private matrix with predicted translation only, preserving the
basis, scale, original record, actor data and original animation clock.
Prediction requires the same live record identity, finite affine matrix,
matching world-space translation, consecutive history, no duplicate actor
or slot producer and a bounded displacement (<=5 world units/tick).
Stationary or unsupported coordinate-space inputs retain native transforms.
The static-scene producer 420C01 is not changed. Only records included in
the existing pre-group-11 snapshot are eligible; producer timing and
actual coverage of this route still require Windows telemetry. It does
not claim full NPC or particle coverage. No native live writes added.
25 potential Track B writes, 75 verified spans. New wrapper preserves
flags and integer/FPU/SSE state and retains original callee cleanup.
Disabled LOD movement uses the original producer tail without saving FPU
state. The shared snapshot grows to 744 bytes (184-byte B substructure).
Track E must reconcile the snapshot and mapped installer counts.

### Consolidated graphics post-scene owner

The combined C port (#16) claims 4774E7 when SceneMSAA is installed, via
gd_scene_end, which calls ms_finish before the original 49B4D0 post.
Track B now selects the same wrapper for extra renders whenever
FEATURE_SCENE_MSAA and FEATURE_GRAPHICS are installed. B does not separately
claim the original post call's instruction bytes in that case: C validates
them and owns the write. The native post function's own signature is still
verified by B. B-only builds or MSAA-not-installed sessions retain the
original post call and validation. Runtime graphics settings are handled
by the graphics owner itself, not copied into Track B. No additional patch
or user option. Keep the shared owner helper in the combined unity build.
Mock owner selection and exactly one native post invocation pass under
ASan/UBSan in both build configurations, and the x86 replay harness
compiles with/without the graphics owner and passes 23 ABI checks.

LOD movement helper, owner/control tests, two x86 snapshot ABI checks and
12 new offline executable checks passed locally. Exact committed runtime
and host-test blob hashes were compared with the tested files. Full
combined mapped matrix and real shared DLL/Windows testing remain pending.

### Rational 90/144/165 Hz phase scheduler

The existing rate control cycles 60/90/120/144/165/180/240 without new
patch sites or activation flags. Every 60 Hz tick retains one native
render; first grid point is (60 - ((frame-1)*rate mod 60)) mod 60,
in units of 1/rate of a simulation tick. Other points are spaced by
60/rate of a tick. Each extra pose uses that actual fractional phase.
For noninteger rates, the existing BEFORE_PRESENT event delays the first
native Present and completed extra renders to their grid deadlines.
Extra rendering starts before the target, and a missed deadline never
abandons an already opened native scene. The scheduler uses the preceding
AFTER_PACE counter as anchor, requires consecutive frame identity and
matching BEFORE_PACE counter/frequency, and leaves native timing globals
untouched. Integral-rate replay retains the existing pre-render wait.
Counters distinguish skipped extra slots and late completed Present entries.

Limitations: native pose still represents the tick start even when its
Present is delayed; extra poses are predicted at the scheduled phase.
The real native pacer reanchors at its own counter; GPU/driver/vsync,
render cost, skipped slots and pacer jitter can prevent uniform physical
scanout. No claim of actual 90/144/165 FPS until Windows capture. Native
smooth mode uses the variable slot count, bounded at three. No additional
write claims; B-only snapshot grows to 752 bytes (192-byte substructure).
Focused sanitizer grid test passed 299,700 exact deadline/phase checks
over 700 simulated seconds. Exact runtime source compiled in the isolated
x86 harness; 23 existing ABI checks, control/owner and native mock tests
passed. Full combined build and runtime validation remain pending.

### Stock material UV smoothing

The material UV row is available immediately in the installed High FPS
page. The native 4FF098 material evaluator updates cached material tables;
do not advance its clock or evaluate into game-owned material storage.
The default NN material callback instead passes texture-stage records
to 72E4B0 at 72F131. B borrows this render-only boundary, observes the
same array/material/model/root and original bytes on consecutive ticks,
and substitutes a private array with predicted U/V values at +8/+C in
32-byte records. Reject differing non-UV fields, unsupported formats,
more than four stages, changed replay bytes, ambiguous duplicate samples
or hash collisions, nonfinite values and changes exceeding .25 UV units
per tick. Bit 30 stages are not changed. Texture selection and all sampler
and color fields are preserved. The hook has a flags-preserving tail path
when disabled. No live material data or animation time writes.
This supports the stock callback only, not arbitrary shader callbacks,
color animation or native material curve sampling. Actual runtime coverage
and behavior remain unverified. Seven new verified spans (one call site),
26 B writes, snapshot 760 bytes (200-byte B extension). No overlaps found
against C #16's graphics write manifest for these seven spans. Host UV
prediction/controls/owner tests, x86 replay compile, two-target ABI checks,
and seven exact PE signatures pass locally. Full build/mapped test pending.

### Particle draw provenance (diagnostic, not smoothing)

Native updates at 50C5B0/4A4AA0 advance effect lifetime/state; do not replay
them. Six calls in the native 4A4F10 wrapper dispatch to thiscall 7CA350.
ECX is effect instance, ESI emitter, EDI optional attachment object;
two stack arguments are attachment and render pass; callee RET 8. The
first argument is NOT a matrix: 7CA2F0 recursively tests an attached
effect, and 7CA350 invokes a renderer-specific virtual callback with a
descriptor built on its own stack. The nested route at 4A4FE3 obtains the
effect from emitter+54 rather than directly from emitter+20.
A shared, flags-preserving tail hook observes only in the session-local
Particle audit mode (no INI setting). It checks readable object ranges
and matching effect pointer, records same-tick emitter/effect/descriptor/
attachment/route/pass/root identity, compares five raw state words at
+F0/+104/+108/+110/+114, and exposes ordinary/extra/matched/changed/
unknown counts. These are calls, not unique particles or actual draws;
the gate can reject a call and the selected words are not the entire
particle state. Ambiguous entries, cache collisions and stale epochs
never become matches. No particle memory or argument is changed.
This is the first evidence-gathering step towards particle smoothing:
renderer-specific particle/billboard positions still need to be located
and verified, and no particle smoothing is claimed yet. 32 B patch sites;
15 additional particle verification spans. B-only snapshot 776 bytes,
220-byte B substructure. Host cache/control/owner sanitizer tests pass,
isolated x86 harness passes 25 trampoline checks, snapshot assertions
pass both x86 targets. Full shared build and live tests pending.

### Shared-main integration of the complete replay/diagnostic slice

The pinned 6bfcd0f feature source is reconciled with the current shared graphics owner and E05/registry-based ImGui frontend. Use Ctrl+Shift+F10 Testing, hold Ctrl to interact; all seven rates and expanded Animation experiments are session controls. No F11/F12 input route is installed. Rate/option commands are validated and queued through the single B native frame owner; AF remains separately applied at the existing native scene boundary. Commands cannot be produced by extra render frames or change a hard-failed replay. Counter resets do not recover a failed native renderer. The new startup options are also exposed by PSUSettings. All 32 verified B sites are installed only if HighFPS is selected; extra policies default off. Graphics capture suspends replay and fractional Present waits. The existing MSAA post owner still verifies and resolves both native and replay frames.

Actual combined mapped executable tests passed (4096 mixed graphics plans, 1024 B plans), 97 native signatures, 25 x86 trampoline checks, 299700 cadence checks, 2393 unified command validation cases, 1000 held-click/focus cycles, 1080 real ImGui panel frames and 24 mouse interactions. Both DLL variants and the native settings GUI cross-build passed. Native Windows/GPU results are still required; particle audit is not particle interpolation, and scheduled rates are not a measured scanout claim.

### Coherent particle batch translation

The two vertex-output classes at vtables 8AD93C/8AD950 share the final
callback 4A3A00. It calls 71DD40 with primitive mode 1, source array and
vertex count. Restrict to vertex layout mode 2 (A36598): both branches
of 71DD40 copy 16-byte XYZ/color records synchronously into their
destination buffers. Other formats, including the mode-4 path, are
not changed. The six existing 7CA350 wrappers now bracket a scope
around the original thiscall (RET 8); nested scopes invalidate the
outer provenance. Only a known emitter/effect/descriptor/attachment/
pass/root, renderer pointer, start clock, positive measured clock
increment (effect +F8; native update 7C9D87), exact source address and
count are eligible. A consecutive ordinary sample must have identical
colors, unchanged count, and one common displacement across all vertices
within 0.0005 units, up to 5 units/tick. The current native bytes must
match exactly during replay. Otherwise retain native coordinates.
No per-particle correspondence is inferred from array order, no state or
clock is modified, and no new particles are emitted. A private aligned
XYZ/color buffer is borrowed by the final submission only.
The separate Particle movement control is session-local and immediately
available, independent of Particle audit. One additional call site
4A3A0E, 12 new dependency spans, 33 B writes. B substructure is 228
bytes, B-only snapshot 784 bytes. ASan/UBSan batch translation/control/
owner tests and x86 C/C++ snapshot assertions pass; isolated x86 build
and 26 trampoline ABI checks pass. This is deliberately narrow coherent
batch translation, not general particle simulation interpolation.
Actual eligible coverage and performance require a Windows capture,
and the combined DLL/installer still needs validation.

Follow-up: mode 4 is also verified (24-byte XYZ/color/UV, jump-table
entries 71E53C/71E54C, copy branches 71DF3B/71E291). Include stride in
identity; all non-position words, including both UV values, must match
and remain bit-identical. Unsupported modes still bypass. Nine further
verified spans, no additional writes. Textured batch ASan/UBSan tests
and exact-source x86 harness/26 ABI checks passed. There is no claim
of individual-particle simulation interpolation or Windows coverage.

### Particle clock receipt correction (post #8 merge)

The previous draw-time read of effect+F8 was wrong: the native update
7C9D50 adds +F8 to +104 at 7C9D87, may clamp the clock, and clears +F8
at 7CA2C6 before RET 4. A valid draw can therefore have a zero pending
increment even when the effect advanced. Intercept the ordinary caller
4A4BDE (ECX=effect, EBP=emitter, one stack argument) with a preserved
pre/post wrapper; call the original exactly once. Publish a same-frame
receipt only if emitter/effect/descriptor/renderer/start/root match,
the prior pending increment is positive/bounded, post clock equals
prior clock plus that increment, and the callee consumed it. Duplicate
or collided receipts, changed renderer/clock, clamped clocks and stale
frames reject. A particle update encountered during replay latches the
existing safety failure. Use the receipt at the scoped particle draw
instead of reading pending time from the effect. The old coherent batch
shape and exact replay-byte checks are unchanged. No new user setting:
the existing Particle movement control activates this path. New overlay
counters distinguish verified ordinary updates and draw scopes without
a usable receipt. 34 total B writes, 236-byte B snapshot (856-byte
combined main snapshot). Four new verification spans (one callsite,
callee prologue, caller args, clock reset/RET 4).
Host sanitizer receipt-to-prediction tests, particle move and owner
tests pass; isolated x86 builds with/without graphics owner and 27 ABI
checks pass. Full mapped installer, combined DLL and Windows tests
remain integration gates.

Additional native investigation: the material evaluator 72C990 calls
72BB90 to copy 80-byte color, 64-byte render-state and 32-byte texture
stage records through nested material pointers before 72C780 applies
40-byte tracks. A shallow clone would overwrite authoritative material
storage. Future native material curve sampling must deep-clone and
relink the affected graph and establish same-time parity before using
fractional results. Particle renderer init 4A3880/4A3660 constructs
36-byte channel-pointer descriptors into output buffers (not stable
individual particle IDs). 4A3750 calls 71D160 for a different XY
screen-space path; its records cannot be treated as XYZ. No independent
particle correspondence or native material sampling is claimed here.

### Read-only native material UV curves

Rebased #23 on main 194ca62, retaining the consolidated graphics changes.
At 4FF098 the ordinary cdecl evaluator 72C990 takes (destination model,
base model, motion clip, time). 72B9C0 allocates/copies the 68-byte model
header and 8-byte material pairs, then 32-byte material records with
relinked +8/+C/+10 child pointers (80-byte color, 64-byte render state,
32-byte texture stages). 72BB90 resets animated child records from the
base. 72C780 dispatches 40-byte tracks. UV track flags 00800000/01000000/
01800000 select U/V/both at +8/+C in the stock stage, clearing bit 30.
Material/stage indices are signed halves of track+8. Key count is +1C,
key address +24. The mask 0xE77 in track+4 selects linear type 2 (73D530
scalar, 73F020 pair) or stepped type 4 (73D3C0/73EFD0). Extended 48-byte
formats and other channels remain unsupported.

Instead of invoking the full native evaluator against a shallow clone,
port the continuous UV-only subset into bounded read-only evaluation.
At most two eligible model evaluations per ordinary frame, up to eight
materials, 32 tracks and 256 keys per track. Observe a consecutive
positive material clock step (<=4 units), only interior direct time
mapping (no wrap/clamp crossing). Copy base texture records into private
storage; require bit-exact same-time parity of every word with the actual
evaluated material. Compute each scheduled fractional pose with identical
non-UV words. Observe ordinary draw ownership and match exact pair/source/
model/current bytes at replay; duplicate producers, collisions, unsupported
clips and observed replay overwrites invalidate results. Existing UV
prediction remains fallback. No native animation clock or material state
writes; no extra calls to the evaluator. The existing Material UV checkbox
enables both paths; native-curve verified/mismatch/applied counts are
separate. 35 B writes, 248-byte B debug snapshot (864-byte combined).

Host-only ASan/UBSan tests for curve math and mock model graph to draw
passed locally; isolated runtime helper compiled to Windows x86 COFF.
13 new profile dependency spans plus callsite derived from the supplied
PE. Full mapped installer, integrated ABI/build and Windows parity/
coverage/performance have not been run in this revision. Actual clip flag
distribution and useful coverage are unknown. No claim of general native
material animation, texture-index interpolation or independently animated
particles.

Follow-up validation: exact material helper and pipeline source blobs matched
the locally tested versions. The extended mock pipeline uses the actual
shared schedule.h (blob 62fc237) and passes 568 fractional draws across
90/120/144/165/180/240 Hz under ASan/UBSan. A focused Windows x86 COFF build
with external mock service symbols compiled the new runtime helper and
the new material wrapper; objdump confirms four copied arguments, cdecl
16-byte cleanup, one native call, one preserved record call, unchanged
disabled tail path and RET. This is one new wrapper check, not execution
of the complete 28-wrapper suite or combined DLL. No direct overlaps with
main's 396 UI, 139 graphics and one resolution claim for the new spans.

### Native curve coverage and bounded signature verification

Particle receipts are now integrated in main 1d2ea92. Reconcile the
remaining material-only changes with that baseline and preserve the
modern controller and research additions. In addition to linear scalar
and paired UV keys, the read-only evaluator now handles stepped keys
(type 4, 8/12-byte records, greatest key time <= sample) and scalar Hermite
(type 32, 16-byte records: time/value/incoming/outgoing derivative).
Hermite uses segment duration multiplied by the outgoing left and incoming
right slopes. Independent RGB/alpha tracks (exact 0x200/400/800/E00/1000
flags) are allowed alongside UV but remain native at the ordinary tick;
these verified handlers write the color child, not texture stages.
Reject unknown texture-affecting tracks, mixed unsupported flags,
invalid indices, nonascending material order and same-time differences.
The 24-byte cubic/time-solved format remains unsupported. No new hook
addresses or user settings; the Material UV checkbox remains sufficient.

Critical installation correction: the shared match() stores at most 32
bytes per verified span. Several material dependency signatures exceeded
that limit; these would reject startup even on the correct executable.
All Track B profile dependency checks now use bounded 32-byte chunks,
including the previously split particle clock reset signature, without
altering write ownership or skipping a byte. The new helper checks the
whole image range first. ASan/UBSan regression mutates all 168 byte
positions of a six-chunk signature and checks the exact failure address.
Seven new profile dependency ranges extracted from the pinned PE; no
new write sites (35 total B writes, unchanged snapshot).

Actual tests: ASan/UBSan curve and pipeline pass; 568 scheduled draws
across six rates plus stepped crossing, cubic draw, mixed RGB/alpha
acceptance and invalid index rejection. Focused x86 COFF helper compiles.
Bounded signature span host regression passes. Full shared DLL build,
full 28-wrapper suite, combined mapped plan and Windows parity remain
pending; git clone cannot resolve github.com in this runtime. Native
reference binary is available locally and matches the pinned SHA.

The new material research is indexed in [the native map](../../../research/aoti-offline/MATERIALS.md). The 51-byte scalar dispatch table signature was corrected after comparing the committed profile with the PE (an extra 0x04 had slipped into the original copied array). The 12 new direct call edges were checked against the original rel32 operands. The complete map verifier and shared DLL remain pending.

### Time-solved scalar UV curves

Type 0x10 uses native 24-byte scalar Bezier keys and a separate time
solver (73DD10 -> 73D950). Implement a bounded read-only subset in
material_bezier.h: ordered time handles, finite values, at most eight
Newton iterations and residual/derivative guards. Reject native fallback
search, ambiguous controls and unsupported paired cubic. Existing
same-time record equality, private fractional slots, draw ownership and
fallback UV prediction remain unchanged. Nine new read dependencies,
no new writes, settings, ABI or snapshot changes. See MATERIALS.md for
native field layout, formulas and code hashes. Host sanitizer numerical
comparison: 6318 accepted of 6400, 82 conservative rejects; isolated
Windows x86 COFF helper compiled. Native x87 execution, complete
integrated pipeline and mapped build still require validation.

### Ordinary fractional visual phase — LOD first

The ordinary state callback 4699B0 calls update traversals 5545A0 and
554600 before adjacent draw A/B calls at 469A2C/469A31. The counter
9A3824 increments later at 477634, inside the maintenance routine
called at 4774DF. Ordinary draw A must therefore see the unchanged
entry tick, not the +1 expected at replay preflight.

Lease slot zero from the same rational presentation grid only at an
eligible ordinary draw A entry with a consecutive prior native pace
receipt and warm field/device/focus state. Clear at draw B entry,
ordinary Present or next frame. Validate rate, tick, root and device
generation on consumption. The baked LOD palette and actor translation
consumers use this independent phase in state 1 (ordinary saved queue)
or the existing replay phase in state 3. Ordinary records additionally
match every nonmutable byte against the group-11 snapshot, exact child,
base, capacity, owner and bounded record index. Only borrowed private
matrix pointers are changed; do not change queue counters, advance
animation, run simulation again or call Present. Existing controls
and combined counters remain; separate ordinary applied counts are
logged and reset with the measurement epoch. No new writes or ABI.

The native camera submit 489B50 also rebuilds view-dependent lighting,
sets projection and other global state. It is not a pure view setter.
Do not broaden ordinary camera scope without accounting for nested
camera/projection owners and task callback side effects. Ordinary
material, general model, native skinning and particle slots are still
unimplemented; see research/aoti-offline/TIMING.md.

4,200 host phase cases against independent integer grid calculation
and 408 single-byte queue mutations passed under ASan/UBSan; exact
helper/test blobs matched. Three new PE spans and nine native direct
call edges verified. Full shared link, combined mapped plan and Windows
runtime coverage/visual parity still required.

### Shared positive visual sample slots

The ordinary fractional grid point is now available to the existing native material UV, native skeletal palette, direct model matrix, and coherent particle movement consumers within the draw-A lease. The authoritative ordinary records are observed before selecting any borrowed private array; ordinary drawing does not set the replay flag. Native material and skeletal producers append an ordinary positive sample after replay slots 1..N rather than renumbering the existing replay schedule. All supported rates require at most three positive slots, including 90 Hz ordinary-only ticks. The material producer retains valid extra samples if only the appended ordinary curve fails. A later conflicting observation invalidates remaining substitutions; it cannot retract pixels already drawn. Direct model/UV prediction and coherent particle translation continue to require consecutive matching observations; no individual particle correspondence is introduced.

Existing settings and ABI remain unchanged. Separate ordinary applied counts for curve, UV, rigid matrix, palette, native skeletal and particle paths are logged and reset with the existing measurement epoch. Camera and other dependent render state are not changed.

Host ASan/UBSan: 4200 grid cases, 5790 extra and 1230 ordinary sample mappings, including 300 ordinary-only frames. The exact material producer and native draw cache pass 1230 ordinary and 5779 extra mock samples after warmup, a stepped ordinary-only key crossing, an appended-slot failure preserving extra replay, and conflicting observations. The native draw cache tests use synthetic palette records, not native motion evaluator execution. No full shared link, native runtime coverage or visual acceptance is claimed for this follow-up.

### Ordinary camera scope

Use group 4 after native shadow composite, and a preserved draw-A
return wrapper. Do not use full camera submit for ordinary sampling:
only the view, inverse and direction object spans, global view and
native light refresh are needed. Two 5-byte native entry hooks
(72FFF0 view and 7211D0 projection) close any live ordinary camera
scope before the original displaced instructions and owner run.
Projection and viewport are never modified by the scope. The
native dirty byte is marked on enter/restore; the light refresh
rebuilds from current native light sources. Existing Camera control
is authoritative; no new INI or debug snapshot ABI. Separate
complete/interrupted/rejected diagnostics are reset with the
measurement epoch. See TIMING.md for native topology and limitations.

ASan/UBSan: 59 translation phases plus 38 individual camera-word
mutations, baseline guards, and actual scope implementation against
mock camera/renderer services (normal return, interruption, selection,
projection, unexpected global writer, device generation, zero/replay
phase and invalid pointers). Focused i686 COFF verified all three
changed adapters, including displaced pointer loads and return stack.
Ten dependency spans / 220 bytes checked against the pinned PE;
17 call edges verified including three already catalogued. No
overlap across eight existing patch manifests; new B write count 37.
Mapped mutation harness extended, not executed here. Native indirect
render/light behaviour and full linked DLL/Windows acceptance remain
unverified. Group 2/shadow and draw B remain native; interruption
does not retract already rendered pixels.

### Automatic visual policy (maintainer directive)

All implemented visual smoothing policies are on by default whenever HighFPS is active. Camera, LOD animation, LOD movement, direct model prediction, native pose sampling, material UV and coherent particle translation are not persistent user-facing options. Testing retains session-local comparison overrides. Diagnostic-only native and particle audit flags remain off; the native sampling path still performs its existing parity checks. Obsolete per-subsystem INI keys are ignored, even if an old test INI disables them. HighFPS master activation and RenderRate are unchanged, as are native eligibility and hard failure guards. This supersedes earlier per-policy opt-in defaults; Windows acceptance remains a release gate.

### CSD private channel evaluation

Read-only scalar step/linear/Hermite, raw step and packed-byte colour sampling from the recovered 24-byte key format; atomic private channel packet with exact baseline and clock/identity checks. No native hooks, live state writes or draw effects yet. Unsupported encoded channel 6 and boundary modes fail closed. ASan/UBSan: 28,673 numerical comparisons, 2,048 matching synthetic baseline receipts, 2,060 rejections, 119 cast packets, 24 atomic failures; focused i686 COFF compiles. 27 pinned PE spans/706 bytes and 24 native call edges pass. See CSD-TIMING.md for effective channel precedence, shared traversal globals, geometry layout and integration blockers. Automatic policy remains unchanged; no new settings.

### Private CSD derived geometry

Fully inherited affine transform and tint composition, both compact/extended quad records, native x87 rotation leaf, staged aspect mapping, per-corner colour multiplication, private output with exact baseline matrix/vertex/tint guards. Caller-owned scratch avoids the large stack allocation. 8192 matrix, 16384 vertex, 2048 packet, 14336 rejection and 65536 byte-product checks pass ASan/UBSan; focused i686 COFF passes (no stack probe). Added 37 read-only PE spans / 932 bytes and 13 direct call edges. Real native receipts, effective parent hierarchy, renderer consumption/borrow lifetime, cast getter parity, callback-safe replay and integration with deferred text/icon queues remain unresolved; no runtime CSD smoothing or patch sites. See CSD-TIMING.md.

### Live CSD receipt observation

Install four checked adapters at 781E0C (scene evaluator call), 781EE0 (post-clock common join, six-byte displaced MOV), 78847B (effective motion channel call), 782026 (scene geometry renderer call). These collect real native baseline channel words and match the evaluated time to the actual clock advance and same-frame native/replay draw. Never write to a live cast, clock, geometry, draw argument, or callback. At most 32 scenes, 64 channel attempts and 128 keys per attempt; accepted tracks retain only two copied key records, not resource pointers. Separate counters report clock pass/reject, native channel parity, native/extra draws, fractional sample acceptance and evaluator calls during replay. Counters reset with the existing measurement epoch. The fractional result is still diagnostic only; neither native cast geometry nor linked text uses it yet. 346 host sanitizer lifecycle cases; exact helper/live adapter focused i686 COFF builds and four trampoline disassemblies pass. Twelve additional PE signature spans/263 bytes and three direct calls checked; no overlap with eight existing write manifests. Total B writes 41. Full mapped installer, linked DLL, actual Windows parity and runtime performance are pending. No new persistent settings or debug ABI.

### Native cast hierarchy candidate

A fifth CSD call adapter at 788766 captures the native cast evaluator's actual resource cast, motion mask, static override mask, logical parent, traversal parent and canvas before evaluation, then the live matrix, tint, channel words and geometry identity after evaluation. At a matched fractional draw the candidate enumerates every cast slot in the native resource/workspace group tables. A bounded parent-first hierarchy requires exact effective-mask coverage, no duplicate/missing casts or unknown external parents, exact native matrix and vertex parity, and consistent native parent identities. Static children follow the sampled parent without requiring their own motion track. Private geometry publication is atomic at scene level (count remains zero on rejection); the quad selector supports both native layouts and the extended-to-compact untextured branch. This is still candidate generation, not live draw substitution. Runtime logs report hierarchy pass/reject and changed casts. Root parent must be a neutral identity sentinel, all three transform inheritance bits must be set, and at most 32 casts per frame, 64 quads per cast and 64 attempted channel tracks are accepted. Full scene census deliberately rejects skipped/cached or unsupported casts, rather than guessing missing motion. No new user options. ASan/UBSan: 240 synthetic hierarchy/draw cases and 23 atomic rejects; focused Windows i686 helper/live bridge and 7-argument trampoline compile (memcpy relocation remains to be resolved in full unity link). 17 additional PE signatures/340 bytes and one call verified; no overlap with eight current patch manifests. Total B writes 42. Full combined build/mapped-plan, actual game coverage, linked text/icon coherence and native vertex consumption remain open.

### First fractional CSD rendering candidate: corner colours

Four six-byte jump adapters at 78ACB2, 78ACE6, 78AD85 and 78AE32 replace only the borrowed vertex argument, then execute the displaced push, ECX assignment and original virtual call. Wrap 78AF00's existing call to scope private geometry until return, with nested scene draws disabling the lease. Initially admit only a complete hierarchy whose derived matrices, inherited tint, positions, UVs and topology are exactly unchanged; per-corner colour words may vary. This deliberately excludes motion of panels or linked text and icons. All four native routes retain their texture, primitive and vertex-count decisions. Validate actual renderer identity A715F0/vtable 85A8DC, exact slots +14/+20 = 785650, vertex format 1/2, frame/root/generation/tick, cast identity, quad index, live matrix/tint, current geometry pointer and native source words. Compact path also validates the actual stack buffer. Scratch contains only one quad and is borrowed synchronously. No native animation state, event or geometry buffer is written. Native 785650 forwards to 71D160, which copies source words to its own CPU or locked-VB storage; Track A already owns 785662 and synchronously copies the source before its coordinate mapping and native call. Preserve that owner and split signature checks around its call. New logs count colour quads applied and route rejection; no new persistent options. 6 pure draw route cases, 116 stale/unsupported cases, 8 live-selector host mock substitutions and 64 rejected route/scope cases under ASan/UBSan. Focused Windows i686 live bridge and five adapter compiles pass, with four jump adapter instruction sequences inspected. 21 new PE signature spans, 373 bytes; total B writes 46. Full native asset coverage, full unity link, combined installer and Windows rendering validation remain pending. An earlier accepted quad cannot be retracted if a later native draw changes; stop substitution on route identity failure. This is an implementation candidate, not evidence that a real PSU menu has exercised it. Transform/tint smoothing and attached text/icon coordination remain outstanding.

### Cast-linked attachment receipts

Observe the single shared inner position-getter call at 785699. The outer wrapper loads inner+2C, and 789190 uses inner+8 as the exact cast/matrix pointer and inner+14 as the aspect numerator; caller-return identity, matrix, actual canvas and native output are recorded before/after the original thiscall (RET 4). Preserve all outputs; do not write caches, glyphs, icons or cast coordinates. Ten verified direct callers store XY into owner fields (+C8/+CC, +BC/+C0, +CC/+D0 or ranking +16E8/+16EC); one subtitle direct-text path, one icon route and two mixed icon routes have been identified. A census records 74 decoded direct calls to the outer getter, not a proof of all indirect callers. Capture at most 128 attempts per frame, ordinary and replay; compare repeated replay receipts against ordinary identities rather than dereferencing stale keys. For a private hierarchy candidate, match exact native matrix and actual getter canvas, require unchanged linear transform and tint, and compute candidate translation delta. Cached origins additionally require matching live owner vtable/project/cache words. Unknown and icon/mixed callers remain unmapped; no spatial substitution enabled. Getter-before-draw and cached-update observations can be joined now, but direct getter calls after the scene draw and deferred font/icon ownership still need a phase-scoped consumer. The candidate count is not a claim of complete attachment coverage. 489 host receipt/cache cases and 21 rejections; 12 actual-observer layout mock ordinary/replay cases and 49 rejections under ASan/UBSan; exact tested helper/live/test blobs matched. Focused i686 observer and RET4 adapter compiled; no full unity link, installer matrix execution, actual Windows parity or visual acceptance. Added 21 signatures (370 bytes), one call receipt (5 bytes), no overlap across eight current manifests. Total B writes 47. No new persistent options.

### Reconciliation with E22

Merge current main 8d2aed6 into Track B. Reconcile eight overlapping files without reverting LiveGraphicsTesting, session UI scaling, or the native settings research. 48 plugin fields (55 minus seven obsolete persisted smoothing controls); HighFPS still opt-in, all supported visual policies enabled automatically after activation. Combined plan expectations preserve the additional E22 live-UI patch count and account for 47 Track B writes. Re-ran existing local sanitizer executables for clock, channels, geometry, receipt, hierarchy, colour submission and attachments; all passed, including 489 attachment translation receipts/21 rejections and 12 live-layout getter cases/49 rejections. Attachment helper/live and test sources match head Git blobs. Verified 71 CSD signature spans (1,346 bytes) against pinned native PE; no intersection with eight current write manifests. These are isolated host and read-only checks, not a combined build or mapped installer run. Full DLL/installer/settings integration and native Windows validation remain Track E gates; direct git transport unavailable in this environment. No additional hooks in this reconciliation.

### Subtitle glyph replay provenance

Reuse Track A's existing glyph enqueue and font draw hooks. The known direct subtitle producer now matches the exact native getter output address to the later wrapper caller frame, then associates the pool slot and enqueue position words with that anchor receipt. At replay, match the unchanged 15-word glyph snapshot, current frame/root/device/tick and presentation slot, and construct a private translated quad after the existing UI scaling. Only the proved subtitle route is accepted; unclassified/cached/icon producers remain native. No submitted pixels, font queue words, native patch count or user settings changed. Logs count linked glyphs, accepted private candidates, missing deltas and rejected receipts. ASan/UBSan: 134 identity/quad cases + 30 rejects; 4 live bridge mock candidates + 14 rejects. Focused Windows i686 bridge compile passes. Local live mock used the actual snapshot struct/index helper reproduced from font_replay.h; full integrated translation unit, native stack provenance and actual renderer still need validation. New shared hook changes require Track A/E review. No spatial submission enabled until the geometry and attachment candidates can be preflighted coherently for the same presentation.

### Performance regression P0: dormant CSD and replay admission

Maintainer reports whole-game slowdown during animated UI. Static audit identifies repeated uncached VirtualQuery calls, full FXSAVE/FXRSTOR pairs in per-cast/getter/channel observers, unrelated glyph enqueue validation, speculative spatial geometry reconstruction with fixed-capacity copies and synchronous extra-render work before native pacing. These are code-derived risks, not measured Windows timings.

- Temporarily move the entire experimental CSD path (including corner-colour substitution) behind a session-only Testing > Animation experiments > CSD research (expensive) switch, default off. Keep checked adapters installed; inactive scene/cast/getter/draw/join adapters branch to original code before B_SAVE, preserving native flags, calling convention and displaced MOV. Existing channel and quad gates remain closed after frame reset. Shared font queue and draw hooks bypass the B observer before the first pointer query. Native UI and its scaling still work; other automatic B smoothing remains unchanged. No new INI keys or native writes. Requested research policy latches only at native frame entry; no live patching.
- Admission uses the existing QPC clock, not game clock writes: initial conservative replay estimate from elapsed ordinary work with 2 ms floor, observed complete extra-frame cost raises the estimate immediately, gradual per-batch recovery reduces excess by 1/64. Require max(current elapsed, slot offset) + estimate + 25% margin + 1 ms native pacing reserve <= 60 Hz tick interval. Check before expensive preflight, after it, and again immediately before beginning replay. Preserve identity/queue checks, all native restore paths and original pacing. An already-started scene is never abandoned. On insufficient budget skip this and remaining later slots. Counters: highfps budget skipped, overrun (past reserved deadline), estimate_qpc, frequency. Guard skips include budget skips. This is conservative admission, not a guarantee against a suddenly blocking driver Present or workload spike. Fractional-grid waits are included in measured costs; may intentionally undershoot requested FPS. Existing pacing logs support checking actual native tick cadence.
- Verification: 174,724 pure budget cases under ASan/UBSan across 90/120/144/165/180/240 Hz and 3 QPC frequencies, measured overrun adaptation and recovery; exact tested helper/test/schedule blobs match. Session control pure sanitizer test and C/C++ x86 snapshot size checks pass; exact blobs match. Five focused x86 CSD adapter reproductions compiled and disassembly checked for native bypass ahead of FXSAVE, enabled save/restore, argument duplication and cleanup. Updated full ABI verifier and live-owner test but did not execute combined TU/installer/owner gates here (direct Git transport unavailable). No Windows timing claims.
- Acceptance: same scene/save at 60/120/144/240 with animated menus, CSD research off then on only for controlled comparison. Capture timing batch elapsed/QPC, actual completed/late/guard/budget-overrun counts, frame times and simulation speed. 60 native ticks per second is the priority; target extra FPS is best-effort. Re-enable production CSD colour only after measured performance and correctness gates.
- Follow-up P1: lifetime-scoped readable-region validation, early colour-only eligibility, only occupied geometry copies, eliminate duplicate channel evaluation; profile native model/particle/LOD/font replay scans before removing safety checks. P2: batch diagnostic logging and add aggregated stage timing/query counts. Hold cached status observer PR #48 until dormant-path integration and measured regression acceptance.

### Performance P1: exact LOD validation and bounded read scopes

Independent follow-up to urgent P0 #52; do not delay P0 integration. In the normal LOD replay path, compare 68-byte records using 17 little-endian word comparisons (byte assembly avoids alignment/aliasing assumptions); mask only the three historically mutable bytes at +22/+23/+42 during seal/finish. Restore those fields directly instead of scanning and taking a modulus for every byte. Preserve full exact ready/restore checks, native queue identity and failure behavior. 29,376 exhaustive bit-mutation lifecycle cases under ASan/UBSan, with deliberately unaligned record storage. Local Linux clang -O2 microbenchmark of six arrays x512 records, 2,000 rearm/restore/finish lifecycles per run: original 867–894 us/lifecycle, changed 56–63 us/lifecycle (three alternating runs); synthetic worst-capacity workload, not Windows or actual frame timing. Seal remains a validate-then-copy operation on the occupied prefix.

For read-only validation, a four-entry region cache lives on the stack only for a single LOD view validation, CSD scene identity check or hierarchy census. No cache survives a native call, allocation, frame, replay or protection change; no write access is cached. Retain committed/readable/protection, overflow and exact span checks. The CSD scene identity path now resolves scene/resource/workspace once instead of querying scene and workspace owner twice. This assumes the selected game-thread read-only routines have stable memory for their duration; it does not guarantee safety against concurrent frees, as with the original VirtualQuery time-of-check/time-of-use checks. 68,608 scoped read validation test cases using mocked queries, including 256 same-region reads with one query, guard/uncommitted pages, cross-region span, scope reset, eviction, overflow and permission cases.

CSD geometry copies only count*stride occupied words into scratch and publication; unused tails are not part of the packet and are left untouched. Existing consumers are bounded by count and stride. Sentinel assertions across 2,048 packets, 8,192 matrix cases, 16,384 vertices, 14,336 atomic rejects; hierarchy 240/23 and submit 6/116 tests pass. A completed hierarchy already validated every same-scene fractional channel, so count those successes rather than resampling for diagnostics; failed hierarchies retain independent track diagnostic checks. CSD remains experimental; no visual coverage change, no new native writes or options. Exact local helper/test blob matches, focused i686 compile no memcpy/memset/memcmp relocations. New production glue and full combined DLL/installer remain unexecuted here. Runtime measurements and further default-path profiling remain necessary. Early eligibility/pure-colour path and font/LOD duplicate validation, stage timing and log batching remain follow-up tasks.

### P1 follow-up: exact font trace sampling and queue checks

Replace per-glyph O(number of logged producers) linear scans in log_font/log_enqueue with bounded open-addressed tables at <=50% load. Keys and limits are unchanged: enqueue outer-or-origin key, at most 512 keys/one sample each; glyph origin/outer/site/region/menu-scope tuple, at most 2,048 keys/six samples each. Exact key comparison handles hash collisions and zero keys. The tables are zero-initialized, never evict accepted keys, and preserve previous single-thread ownership. Bounded storage increases from 50 KiB to 104 KiB; no per-glyph allocation. The existing synchronous emit remains unchanged; this batch reduces CPU lookup cost, not logging I/O. Local Linux clang -O2 saturated diagnostic benchmark (2,048 keys, 1M repeated suppressed lookups per run, three runs): original 323.62/344.17/333.52 ns, new 9.05/8.85/9.21 ns, roughly 37x in the isolated lookup, not an actual gameplay benchmark.

Font tags are saved/compared as exact little-endian words, including all original object representation bytes and an explicit final partial word if needed. No probabilistic hash equality or mutation guard removed. Split replay preflight into cheap state/queue/identity checks before slot wait and complete exact glyph-tag/LOD checks afterward, immediately before replay. Native flush still verifies exact tag and glyph record words; LOD restore still performs exact comparison and restoration. In P0 #52 integration, use basic preflight for the early budget check and retain full b_preflight after waiting. No cached permission spans or queue validation across native calls. 218,050 differential sample decisions (including caps, collisions, zero keys, existing/new keys) and 1,053,700 exact tag comparisons/mutations across 0..256 bytes and four alignments passed ASan/UBSan. Exact helper/test blobs match, focused x86 compile produces no CRT memory relocations. Full combined builds and native timing pending. No new persistent controls, patch sites, log format changes or feature expansion. P0 remains priority; #48 held.

Corrected the earlier P1 query callback to use unsigned int, matching BReadQuery exactly (Windows u32 is unsigned long; equal width does not imply compatible C pointer types). New trace/tag helper storage also uses unsigned int. Added a focused Windows x86 /WX COFF compile to the hotpaths runner using the real u32 typedef; local ABI mock passed with no CRT memory relocations. This does not replace full proxy linkage.

### P1 runtime profiling: pacing windows and replay stages

One aggregated highfps perf line per 120 consecutive state-5 native pacing intervals, including the native-rate 60 comparison while the HighFPS feature is installed. Use actual QPC samples at existing before/after pacing boundaries and actual simulation counter differences, not completed-extra or pacing call counts as a surrogate for simulation speed. Native work (previous after-pace to current before-pace), whole replay policy callback (including slot waits, skips and diagnostic work), and native pace tail partition the measured interval. Setup, Draw A, Draw B, reset/post/Present (includes fractional-grid wait), and restoration are nested accepted-replay stage spans; they are not additional time beyond replay_policy and do not measure isolated GPU execution. Stage counts are per measured replay; skipped/failed preflight cost remains in the total policy callback. Record counts, raw QPC totals and peaks, frequency, elapsed ticks, observed simulation advances and actual Track B VirtualQuery invocation counts split ordinary/replay policy. No per-object clocks or writes; 3 QPC samples per native pacing interval and 6 per started extra (including start checkpoint), plus existing scheduling clocks. Only count queries once a window is anchored. Skip turbo/capture and discard mixed windows on scene/root/device/rate/frequency or native-frame discontinuities, backwards/failed clocks, unexpected tick change inside pace or counter jump >4. Reset partial window on existing Testing control actions. No timing data controls admission or native state. Report excludes its own emission time; the next interval includes it. If no eligible continuous window, no profile line. No new patches or persistent settings.

40,813 host ASan/UBSan cases exercise exact stage partition, 60/120/180/240 synthetic workloads (including half-speed counter cadence), multiple batches, wraparound, reset/overflow, query accounting and invalid time/identity. Source hashes match tested helper. This is aggregate CPU/wall-clock instrumentation, not Windows performance evidence; combined proxy build, mapped installer, and actual measurements pending. Integrate with #52 before collecting baseline; P0 final budget measurement should remain after all admitted work, and do not move native restore operations. Compare the same save and menu animation at requested 60/120/144/240; calculate actual ticks/s = ticks*frequency/elapsed, mean stage ms = 1000*total/frequency/n, peak = 1000*peak/frequency. Avoid adding stage totals to their inclusive replay_policy. CSD research remains disabled in the production comparison. Further work: log I/O batching (shared owner coordination) and actual profiling-driven optimization.

Use `python report_highfps_perf.py psu-ui-trace.log` for readable ticks/s, interval, query counts and mean/peak stage milliseconds. Offline decoder validated against 18 synthetic complete records (including totals above 32 bits) and 90 malformed records. The focused x86 /WX aggregate helper ABI test with the proxy's real unsigned long u32 and 64-bit ticks compiles without CRT memory/division/stack-probe relocations. The actual timing observer and full combined DLL still need integration testing. Do not treat nested stage totals as additional time beyond the total replay policy. In the 60 Hz comparison HighFPS must be installed, with rate selected to 60 in its live panel. Logs are one extra record per complete window; existing synchronous logging sink is not yet batched.

### Optional offline timeline capture (Tracy / Perfetto)

Tracy 0.15.0 (upstream tag v0.15.0, f2a4f25) supports C zones and a C++ client, but its live client is not integrated yet. The proxy's bare build is CRT-free, ImGui build uses a C++ runtime, and DllMain performs installation under the loader lock. A live client needs a proven startup AND shutdown boundary outside loader lock, x86 linkage (MinGW is not a well-supported Tracy platform), version-matched viewer, dependency license and network restrictions. Do not start Tracy in DllMain, pin the proxy or assume process termination substitutes for documented manual shutdown. Direct archive download unavailable in sandbox (DNS). Reviewed upstream v0.15.0 CMakeLists.txt, TracyC.h, TracyClient.cpp, manual and import/src/import-chrome.cpp. Instead implement a dependency-free capture compatible with the upstream importer, preserving existing QPC measurements; no additional timing hooks, threads, allocation, networking or settings. This is not live Tracy sampling or GPU profiling.

Build only a developer ImGui DLL with PSU_PERF_TRACE=1 in the environment when running build-imgui-cross.sh or build-imgui.cmd. Default builds compile out capture storage and code. Select the desired render rate and CSD research policy, then click the existing Testing > Reset counters command and exercise the animated UI. Capture arms for the next complete continuous 120 native pacing intervals; discontinuities restart the pending window, any other control action cancels it. On success one fixed file psu-perf-trace.bin is overwritten, and a success line is emitted. Wait for that success before using the file; failure or cancellation can leave an old/partial capture. Bounded 4096 x 32-byte records (128 KiB developer-only storage), typical max supported cadence 2160 rows +64-byte header =69,184 bytes. Scalar writes piggyback on bperf_span without new QPC calls. File opened only on completion, two synchronous writes after measured window; may stall the following frame, which is not part of this capture. Header includes rate, QPC frequency, interval/tick counts, query totals and endpoints, rows include stage/frame/tick/replay slot and QPC begin/end. No data is written on each frame. Existing aggregate output stays unchanged.

Convert with python export_highfps_timeline.py psu-perf-trace.bin psu-perf-trace.json. Open JSON directly in Perfetto UI, or run tracy-import-chrome psu-perf-trace.json psu-perf-trace.tracy (the upstream import utility may need to be built separately; match the viewer version). Then open .tracy in Tracy. Upstream v0.15.0 import code explicitly supports B/E zones, i frame markers, C plots and M thread metadata. Export validates entire native/replay/pace partition, nested five-stage slot ordering and containment, exact binary length and timestamps, and emits ordered begin/end events to avoid nesting ambiguity at equal timestamps. One synthetic thread is labelled recorded game thread, native interval markers are not extra Present markers; plot reports aggregate simulation ticks/s and query counts. No native stack samples, GPU timers or ETW claims. Actual wall-time Present includes waits. Existing 40,813 aggregate tests rerun with capture disabled, synthetic max-rate capture 2160 records with ASan/UBSan, 4443 balanced exported events and 20 malformed captures rejected, focused i686 /WX capture helper compile with no CRT memory/division/stack-probe relocations. Exact helper/export/test blobs match. Full developer/default DLL and actual viewer import/runtime tests remain required; no Tracy dependency downloaded or linked. P0 #52 and P1 #56 merged in 8d181dc; this follow-up preserves their merged dormant CSD and measured budget checks. This development capture is optional, not a new user setting.

#### Developer-only sampled hook attribution

The broad replay zones identify expensive frames, but not which B observer is responsible. In the same explicitly armed PSU_PERF_TRACE capture, classify existing b_record callback IDs into ten families: camera/ordinary lease (13/16/17/77/78), group/LOD lifecycle (20), font flush (11), LOD selectors/producers (58/68/69), model (59), native motion (60–67), material (70/76), particles (71–75), CSD (79–93), failed vertex lock (40). Keep native and replay-policy phases separate. Exclude frame/pace/replay owner IDs (12/56/57/8), unrelated hooks, non-owner thread and restoring callbacks. Shared Track A glyph enqueue/raw draw instrumentation is not in b_record and is not measured here. The normal build compiles this out; capture-disabled developer builds do not sample callbacks.

Count outer entries, nested entries and actual B VirtualQuery deltas within each outer callback. Nested time/queries belong to the outer family; no double-counted nested timing. Start/end QPC only for selected outer invocations: first invocation and one dispersed sample per subsequent complete 64-call block, independently for each phase/family. Record sample count, missed clocks, sum and peak; do not present sample mean as exact total or measured worst-case. Sampling is deterministic and may miss intermittent expensive calls. Callback body timing starts after native adapter saves and thread ownership checks; excludes native called-function execution outside callbacks and the FXSAVE/FXRSTOR adapter cost, and includes any synchronous work performed by the callback itself. Epoch reset invalidates in-flight tokens; capture discontinuities reset all counters. Preserve caller LastError across the sample clock and at original callback exit. No changes to policy, native writes or trace file format. There are two extra log records only after successful capture, with same rate/frequency/end timestamp to match the binary. Saturating counts, 64-bit raw timing totals. Report with `python report_highfps_hooks.py psu-ui-trace.log`. Compare invocation count, query count, number of samples, sampled mean/max, not an extrapolated claim of exact CPU cost. Use overall timeline and aggregate measurements for actual frame budget.

Local ASan/UBSan: 83,306 helper cases (including 81,920 outer/nested lifecycles, per-block sample selection, phase/family mapping, stale reset and clock/overflow failure), unchanged 2,160-row binary capture byte-for-byte, 40,813 aggregate regression cases. Strict x86 helper compile (/WX) no CRT memory, division or stack-probe relocation. Offline decoder 6 complete/36 invalid records. Exact helper/test blob hashes verified. New glue and full developer DLL not compiled/executed here; actual Windows capture and profiling overhead remain unmeasured. No live Tracy integration or extra dependency.

### Fractional presentation wait accounting (post-E28)

The E28 budget estimator measured the entire started replay, including the intentional fractional-grid wait at RENDER_BEFORE_PRESENT (90/144/165 Hz). Admission already reserves max(slot offset, elapsed), so the same planned waiting time could inflate the next cost estimate and unnecessarily reject slots. Credit only the scheduled part of a successful measured wait (target minus first QPC if positive). Oversleep past target, failed/backward-clock/spin-limit waits, GPU/driver blocking Present and all setup, draw, cleanup and restore work remain charged. Reset credit before each admitted replay; never accumulate multiple credits; ordinary Present receives no credit. Subtract the valid credit from full 64-bit measured replay duration before clamping to one tick; impossible credit larger than elapsed is ignored. Admission still reserves max(offset, elapsed), 25% estimated-work margin and 1 ms native reserve. This remains conservative because it budgets all measured work after the target, rather than modelling pre/post-Present separately. No changes to actual wait timing, patch sites, native game clock, settings, completion checks or overrun counter. Initial estimator may still include ordinary waits until recovery. A blocking driver or sudden workload spike can still exceed the deadline; no Windows FPS claim.

47,304 synthetic fractional-grid wait tests across all 3 rates, 3 QPC frequencies, all 60 cadence phases, varied start/work costs, oversleep and failure; 12,357 synthetic admissions become possible after removing double-counted waits (not a measured FPS improvement). Existing 174,724 replay budget cases pass. Strict focused x86 helper compile with initialized state and exported observation/admission interfaces has no external CRT relocations. Re-ran previous hook attribution (83,306), aggregate (40,813), 2160-row capture byte equality and hook log decoder (42). Exact helper/test hashes matched. Full combined build and native Windows runtime remain required. Timeline PR is reconciled with current main before review, and the change retains all E28 integrated policies. No expansion of CSD feature scope.

### E30 follow-up: bypass unarmed entry callbacks

E30 (59b3081) integrated the optional timeline and sampled attribution through 797ae6e, but the later fractional-grid budget fix remains unique in #62. Reconcile with E30 using its tree and preserve all other track changes. The eight simple entry adapters for camera, draw B, font flush, LOD palette selection and four model submission routes now check b_armed before entering B_SAVE. Their b_record branches already do no work when unarmed: camera/draw B/font are below the common !b_armed guard, and LOD/model selectors return on !b_armed before inspecting native data. At native 60 rate, outside field state, or other suspended frames, restore flags and tail-jump to the exact existing original target without saving x87/SSE, calling GetLastError/GetCurrentThreadId or entering the observer. The gate reads the existing frame-latched policy; the armed path preserves the original callback ID and B_SAVE sequence. No new native writes, no changes to paired entry/exit, owner, lock/failure or restoration adapters. It does not optimize these callbacks during active HighFPS. The optional profiler now intentionally excludes these unarmed no-op adapter entries. Note initial macro version failed clang-cl due to labels across separate asm blocks; replaced with single multiline blocks, compiled successfully. Focused harness with actual x86 u32 typedef, same B_SAVE and eight gate bodies compiled /WX; objdump verified all eight inactive prefixes, both jump relocations to the same target, flags and register/FPU save/restore on active path, callback count and no RET. Full verifier updated; actual whole proxy and Windows execution not run here. Reran existing scheduler binaries: 174,724 budget and 47,304 wait cases pass; tested helper and test hashes match pending #62. E30's cross-builds and mapped tests cover its pinned earlier revision only. No additional measurement infrastructure; native timing remains the key acceptance gate.

### Post-E31 material observer hot path

Use one four-region read scope per material evaluator return callback for graph headers, pairs, descriptors, clip/track arrays and texture records. Native key sampling remains independently checked; no cache crosses an evaluator call or frame, and no native writes or calls occur inside the scope. Keep owner/source invalidation (including unsupported producer and replay overwrite), clock observations, two-attempt cap, equality checks and private pose publication unchanged. At unarmed native frames, both material adapters now tail-jump before register/FPU preservation; the callbacks already reject unarmed frames, and the frame owner clears material histories on discontinuities. No new native patches or settings. The graph mock adds query count and fresh-scope/invalid-pointer assertions. Local focused differential read helper: 65,536 checks, 16,384 independent vs 2,419 scoped mock queries, 66 same-region checks require one query. Not a gameplay measurement. Full pipeline, combined build, ABI verifier and Windows acceptance still required.

### Active callback read scopes (post-E31)

Reuse the same bounded read-region validator for model draw identity, material upload, particle update identity and draw provenance, and each independent native skeletal preflight (evaluator, hierarchy before/after and palette). Scope lifetime ends before any subsequent native call; no cache is used to validate a later callback, and no native state is written by the validator. No changes to source identity, eligibility, native calls, per-phase parity comparisons or publication. The standalone native pipeline fixture used a stale two-argument draw selector; updated it to the explicit phase contract and added a four-query expectation for its one-region successful skeleton path. Added a synthetic callback-span regression to the existing hot-path runner: 113,152 ASan/UBSan equivalence checks, 113,152 independent versus 55,632 scoped mock region queries, guard-page changes rejected with fresh scopes. Actual Windows layout and timings, full fixture suite and combined build not yet verified. No added hooks, persistent settings or changes to smoothing defaults.

### Native parity comparisons (post-E32)

The native skeletal sampler's same-time and post-fractional source checks require only finite numerical equality, not a changed-component count. Use dedicated early-reject comparisons for the 48-byte local and 64-byte matrix records; ignore only the two known local padding words and accept either sign of zero as before. Keep the complete difference counts for actual fractional samples and retain every native evaluator/hierarchy/palette call and every source parity check. No change in sample slots or eligibility. The exact modified header and differential fixture passed 25,604 ASan/UBSan decisions (finite/nonfinite pairs, signed zeros, padding, invalid sizes, every word at maximum bone count); focused i686 clang-cl /WX helper object has no external relocations. Full native orchestration, combined build and Windows performance remain unverified. No new native writes, hooks, settings or profiling facilities. No claim of gameplay speedup.

### Prepared material curve sampling (post-E32)

Within the read-only material evaluator-return callback, prepare a per-material bounded plan of at most eight UV tracks, validating track layout, unique channel ownership and complete finite monotonically ordered key arrays once. Sample baseline before any fractional output; preserve byte equality against native output, per-phase clip/track ranges, exact arithmetic, step boundary semantics, existing Bézier solver and appended-ordinary partial failure rule. Binary upper-bound search replaces linear segment search. Plan is stack local; no native calls or native writes, no borrowed key pointers survive the callback. The old independent scalar sampler remains the reference for differential tests. Preparation may read keys before rejecting an out-of-range individual track time; all reads remain checked. 30,044 ASan/UBSan reference decisions and byte comparisons passed; the stress fixture reuses each prepared plan over 37 times (20,066 old vs 546 prepared mock key reads, not representative of per-frame phase count). At 240 Hz the production baseline + three sample path needs one key validation per eligible track instead of four. Focused i686 clang-cl /WX helper compile passed. Added one-key-read assertion to the actual pipeline fixture, not executed in local environment. Full combined build and Windows acceptance still required. No new patch sites, settings or new profiler infrastructure.

### Model palette admission reuse (post-E33)

E33 integrated #76 through e3c22a3 and ran the full native/material pipeline and ABI tests for that revision. Preserve its current main tree; the later native parity and prepared material work remains unique and unchanged. Model replay now classifies moving/static bones and records successful phase-independent admission for the private previous/current palette snapshots after the first fully successful phase. Subsequent phases reload the validated basis rows and translation delta without repeating finite, affine, orthogonality, determinant, or motion-discontinuity checks on immutable copies. Live source equality, history key, tick continuity, poison state and phase-dependent normalization remain mandatory on every draw. Failed phase does not poison another phase; preparation resets on next observation, history clear/reuse remains frame-gated. All native pointers and writes unchanged. Adds 32 KiB bounded private history storage across 128 slots, retains scratch alignment. 8,804 differential palette decisions with exact successful output bytes passed under clang ASan/UBSan, clang O2 and GCC O2; 256 moving bones across three phases decode 512 instead of 1536 matrices. Focused real x86 typedef clang-cl /WX compile passes, only existing `__fltused` undefined. Source and test blobs checked against local files. This counts decode calls, not FPS; at 120 Hz with a single extra phase there is no cross-phase saving. No native patches, settings, dependencies, or phase changes. Combined latest pipeline/Windows performance not yet verified.

### Baked LOD and particle prediction (post-E33)

LOD baked palette pair admission may be reused within one frame only after full successful interpolation. Eight direct-mapped private snapshot pairs (262,272 bytes total) are keyed by current frame, native source identities and bone count; both live spans still pass native read guards, and every source word must match before cached admission. A miss copies both sources and validates the snapshots with the original affine/rotation checks; any mismatch or collision rebuilds, never publishes stale data. Phase-dependent interpolation/normalization and original rotation threshold remain unchanged. No native data writes. 7,168 differential decisions and byte-identical accepted outputs versus the independent previous scalar reference under clang ASan/UBSan, clang O2 and GCC O2; 512 versus 1,536 decodes for a 256-bone pair across three phases. Fresh frame, mutation, collision and invalid source tests pass. Snapshot copying adds work on cache misses; actual hit rates, especially at 120 Hz, and performance require Windows measurement.

Particle prediction retains the complete live source equality and clock/shape/color/UV guards, but writes each XYZ once and copies only the untouched payload words. No change to the floating point expression or interpolation coverage. The caller supplies distinct private scratch and never uses a failed prediction, so failure scratch contents need not match the previous implementation. Output stores per vertex: seven to four (XYZ/color), nine to six (XYZ/color/UV). 28,448 differential decisions, 4,572 bit-identical accepted outputs under clang ASan/UBSan, clang O2 and GCC O2; all supported batch sizes and both layouts. Both exact helper headers compile focused i686 clang-cl /WX with only expected __fltused undefined. New tests registered in existing runners. Combined proxy build, mapped gates and Windows timing remain outstanding for this revision. No new patch sites, dependencies, settings or native writes.

### Model history lookup hints (post-E33)

The model history array has 128 large entries (~48 KiB palette payload each), and the original scan visits these widely separated entries for ordinary observations and predicted draws. Add four non-owning slot-index hints per hash bucket, stored separately from each entry's authoritative key/frame fields. Each hinted hit validates a live frame and the complete seven-field model key. Hints may be stale or evicted; a miss falls back to the original linear search, including preference for an existing expired matching key over the first reclaimable slot. The same capacity, slot order, tick/poison handling and live palette checks remain. No hash collision discards history. Clear both frames and hints on discontinuity; no cross-table global state or native changes. Adds 2,048 bytes and preserves 16-byte scratch/entry alignment.

150,860 differential lookup decisions matched the original linear implementation, including saturation, five-way collision, churn, stale index reuse, invalid keys, rollover and clears. Stable 128-model fixture (60 ticks, observation plus three lookups each): 30,720 hint hits, 37,440 candidate probes instead of 1,981,440 linear probes. This is a synthetic count, not a measured frame time; misses pay extra bounded hint checks. Clang ASan/UBSan, Clang O2 and GCC O2 passed; reran 8,804 model prediction cases including exact palette bytes and duplicate poison. Focused i686 clang-cl /WX initially emitted CRT memmove for shifting four hints; volatile stores eliminate it, verified object has only expected __fltused undefined. Exact test/helper hashes checked. New test registered in native pipeline runner. Combined build and Windows timings not yet verified. No new patch sites, settings, dependencies or profiling facilities.

### Native motion-clock and LOD actor lookup hints (post-E33)

Use a single non-owning slot hint per hash bucket in the 128 native clock and 256 actor position entries. The authoritative slot lookup remains by motion owner or actor address (not the complete continuity key); the original full model/clip/time or vtable/model/root continuity checks and duplicate poisoning still run after lookup. Validate hinted slot bounds, live frame and owner/actor identity; on collision, expired/reused slot or miss, retain original first-match and first-reclaimable linear search. Hints are cleared with the table, never own or evict history. Adds 1,536 bytes of private data, no native patches, settings, or dependencies.

323,424 differential decisions and authoritative slot state comparisons against the original linear functions passed with clang ASan/UBSan, clang O2 and GCC O2. Stable 60-tick full-table fixture: native clock 495,360 -> 253,320 candidate probes (3,600 hint hits); LOD actor 1,973,760 -> 1,197,480 (5,940 hits). Counts include one hint probe on each eligible lookup and the original scan on a miss. Random churn, saturation, repeated observations, invalid positions/keys, rollover and reset tested. Focused i686 clang-cl /WX compiled with only expected __fltused undefined. Both complete changed headers and focused fixture hashes matched committed blobs; fixture uses the actual bone/record constants and mutable-byte predicate locally, not a full proxy build. Misses incur one additional probe; runtime benefit and latest combined build remain unverified. Camera and logging changes deferred. Keep existing #76 optimizations.

### Periodic counter logging (post-E34)

E34 integrated #76 through 1d51209, including all earlier material, palette and particle optimizations; five x86 targets and associated host/mapped gates passed. Reconcile the remaining model and actor lookup changes against E34 without reverting its current source tree.

The shared log sink previously opened, appended and closed psu-ui-trace.log for each periodic HighFPS counter line. Use an explicit local 2,048-byte batch only within b_log_counts, including its native motion counter lines. Preserve every existing line, field, order, per-line truncation, CRLF and filename; flush at whole-record boundaries, and flush before an oversized record's ordinary emit. No new thread, persistent handle, process-wide buffering, deferred task or frame cadence change. Fault reports, ordinary shared log callers, performance-window summary and developer trace writes remain immediate. OutputDebugString now receives a grouped multiline message for each batch rather than one call per line; concurrent independent log writers may interleave only between batches. A failed append can lose a larger group than before, and I/O remains synchronous. LastError restoration and existing no-retry failure policy retained. The 18 possible counter lines (16 regular + 2 native) can fit in one append with typical shorter lengths; maximum 237-character line fixtures use three appends. No promise about actual report sizes or Windows frame time.

1,005 mock batches passed byte-equivalent concatenated file/debug output, bounded capacity, oversized direct path, invalid bounds, failed open/write, short write, empty flush, and LastError tests under clang ASan/UBSan, clang O2 and GCC O2. 18 x 100-character mock records reduce 18 opens/writes/closes/debug calls to one each. Focused i686 clang-cl /WX freestanding report object imports only the six existing Win32 logging APIs; no CRT or stack probe dependency. Exact helper and test hashes checked. The mock native probe fixture receives a matching opaque batch stub; full current native pipeline and combined build remain unverified locally. No new native patches, settings or dependencies.

### Render replay pass audit and safe dispatcher/LOD changes (post-E35)

E35 integrated #76 through 39fb1c8, including all model/clock/actor history lookups, full 65,536 mixed and 1,152 HighFPS mapped plans and five x86 targets. The outstanding log batching is reconciled with E35's formatted core/log.inc without reverting its appenders. Reran 1,005 ASan/UBSan log batches and focused x86 import inspection (only six existing Win32 imports) against the exact new sink blob.

Pinned AOTI offline executable, 6 native body hashes, 56 ordered bucket calls, 7 direct calls and 13 COM call receipts pass; see [HIGHFPS-REPLAY-PASSES.md](../../../research/aoti-offline/HIGHFPS-REPLAY-PASSES.md). Bucket 2 is embedded in a conditional shadow setup/dispatch/composite transaction, including clear of color/depth, 1024-square viewport, device/COM restoration and camera restore. Skipping the bucket alone destroys its contents; skipping the whole transaction is not established safe. Preserve both complete native traversals and shared graphics post owner. No reuse of stale depth/normal/AO, predicted casters or UI. No new patch sites.

Unarmed group hook now bypasses register/FPU observer save/restore, executing the exact signed EDI compare and original fall/taken branch. Active path unchanged, including thread guard, camera lease, LOD lifecycle and group provenance; deliberately excludes unarmed no-op group entries from developer hook attribution. Focused i686 clang-cl /WX object inspection verified both branch pairs relocate to the original fall/taken addresses, one active callback ID 20, balanced flags/registers/FPU, zero inactive calls. Full verifier updated, not rerun on whole proxy here.

LOD actor prediction now uses the same existing masked four-byte comparison kernel as LOD queue validation, covering all 68 bytes except exactly +22,+23,+42 (hex). Reduces comparison loop from 68 byte iterations to 17 word iterations on matching records. 348,160 differential cases across each possible byte value, each offset, four alignments and five phases; 16,660 exact accepted matrices under clang ASan/UBSan, clang O2 and GCC O2. Full modified lod_world.h and test hash matched local; relevant existing lod_replay.h helper prefix matched exact blob; remaining unrelated locally transcribed header differs, so do not claim whole-header hash parity. Changed actor fixture to use actual shared helper and reran 323,424 lookup decisions. New regression registered in test_lod_world.py. No timing or rendering performance claim; actual pass elimination requires a validated resource/state and caster-input contract plus native timing. Combined build/current Windows runtime remain unverified.
