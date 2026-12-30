# Native rate and gameplay timing — recovered historical branch research

Archive recovery pass 19, 2026-12-16. The archived session **Review Gems Architecture(1).md**, rendered lines 6680 onward (pass 13/24, R4 timing architecture synthesis), identifies parallel native-rate and integer-step research that was not integrated into the common research tree. The original session named the pinned revisions 3d308526db19fa8b122052f2356e07935e95266e and fc00d4d9fa667074cfed0fe4f16cca1307b4d51a. This recovery used the latter and the later native-rate-research head 5dea59e965cb8ea83967786fe63bdb1d294d1be8. Main before recovery: 4f7ef34e382462c2c5206797bbccd0eee7cccd6c.

## Scope and evidence discipline

The following 17 original Markdown and TSV blobs (312,789 bytes) were absent from main at their original paths. They are restored without editing their contents or merging any experimental runtime implementation. Where both branches contained a file, the blob was identical. Existing main files, including native symbol/field/call tables and the current timing reference, are not replaced with historical versions.

These are historical research snapshots, not statements of current runtime support. The original documents describe earlier static PE checks and host model tests; none are rerun in this pass. Some documents refer to experimental headers, verifiers and model tests on their source branches; those executable sources are not imported. Use the pinned source tree links below for those historical dependencies. Current native research and active workstream acceptance rules take precedence. No FPS policy, hook, build or profile changes.

## Findings agents should not have to rediscover

- The original engine already selects multiple native nominal update rates, including a conditional 25 Hz case. It maintains both floating fractional timing scales and integer timing quantities. The integer platform multiplier becomes zero above 60 Hz, while floating scales remain meaningful. The original direct-reference census contains 1,215 occurrences across ten tracked addresses; it is not a count of needed fixes.
- Native skeletal, material and CSD evaluators already have fractional clock inputs. The archived timing synthesis recommends investigating native high-rate execution with selective discrete-rate owners, not assuming every visual system needs reconstruction. This was an evaluation direction, not production acceptance.
- Movement research distinguishes decaying displacement envelopes from a general integrator or collision solver. It documents discrete angular recurrence, age-based target refresh, saturation, and interactions with copied/reset age state. A rate-scaled float alone cannot preserve every discrete recurrence.
- Actor-age research records 74 direct offset references, four record imports and two additional whole-record writers, including reset and copy semantics. Raw age is not universally elapsed time; the original model explicitly excludes unverified collisions, RNG, eligibility and visit cadence.
- The motion-scale audit separates fractional accumulators from integer conversions, event selection windows and count-derived timing. It also corrects an earlier apparent divide-by-zero classification. Preserve the negative result rather than reopening the same candidate without evidence.
- The archived ledger status is 115 work packages, four closed and 566/1,215 direct timing references still in unclassified queues, plus 258 constructor references. These numbers belong to the pinned snapshot, not a current completion assessment.

## Restored source inventory

Original Git blob SHA and source revision are recorded below. All paths are relative to the repository root. The two source trees are [native-rate research](https://github.com/s-ilent/psu-shell-dev/tree/5dea59e965cb8ea83967786fe63bdb1d294d1be8/research/aoti-offline) and [integer-step audit](https://github.com/s-ilent/psu-shell-dev/tree/fc00d4d9fa667074cfed0fe4f16cca1307b4d51a/research/aoti-offline).

| Research file | Original blob SHA | Source revision |
|---|---|---|
| [ACTOR-AGE-ENVELOPE.md](../../research/aoti-offline/ACTOR-AGE-ENVELOPE.md) | `33a446157f20936087fa0c4a326801a2ac4b40ab` | `5dea59e965cb` |
| [INTEGER-DIVISIONS.md](../../research/aoti-offline/INTEGER-DIVISIONS.md) | `59831929995f8f162fb9dc42362b07718b2498ed` | `fc00d4d9fa66` |
| [INTEGER-RATE-AUDIT.md](../../research/aoti-offline/INTEGER-RATE-AUDIT.md) | `14acfce31669ad5105ca863f45a247f890fe9636` | `fc00d4d9fa66` |
| [INTEGER-STEPS.md](../../research/aoti-offline/INTEGER-STEPS.md) | `e9421845b180e5910a4519dc24bfb804e81195db` | `fc00d4d9fa66` |
| [MOTION-SCALE-AUDIT.md](../../research/aoti-offline/MOTION-SCALE-AUDIT.md) | `6afe6ca25be188b596924f00cee0022a8c37564a` | `fc00d4d9fa66` |
| [MOVEMENT-STEPS.md](../../research/aoti-offline/MOVEMENT-STEPS.md) | `77e0ae35c2f2bbf2eab0493268f7183235fe3e75` | `fc00d4d9fa66` |
| [NATIVE-UPDATE-RATES.md](../../research/aoti-offline/NATIVE-UPDATE-RATES.md) | `ad55e8eda2b77e2e1ec2f4776e6f8fc7aaf43812` | `fc00d4d9fa66` |
| [period-candidates.tsv](../../research/aoti-offline/period-candidates.tsv) | `48d6170aeab585b37b99cb6c79a80d283d59676e` | `fc00d4d9fa66` |
| [RAMP-CANDIDATES.md](../../research/aoti-offline/RAMP-CANDIDATES.md) | `2d5c23428789f9d81d94fd8bf75b0af0f98b00d1` | `fc00d4d9fa66` |
| [RATE-FOUNDATION.md](../../research/aoti-offline/RATE-FOUNDATION.md) | `e7467646854811cc557e010402952cba2e776355` | `fc00d4d9fa66` |
| [RATE-LEDGER-STATUS.md](../../research/aoti-offline/RATE-LEDGER-STATUS.md) | `e38581ee08259f31c49b0f76e65e48e593fc0f72` | `fc00d4d9fa66` |
| [RATE-LEDGER.md](../../research/aoti-offline/RATE-LEDGER.md) | `7690f7ed88afed7b298eaca37ea2baf0659b4b82` | `fc00d4d9fa66` |
| [rate-reference-index.tsv](../../research/aoti-offline/rate-reference-index.tsv) | `6a6ead741120f55aeb59cb56a00c10285a9bdc20` | `fc00d4d9fa66` |
| [rate-reference-ledger.tsv](../../research/aoti-offline/rate-reference-ledger.tsv) | `6f30ec005f8bef4700f2edd1e9ecb46d9ec04cd5` | `fc00d4d9fa66` |
| [rate-work-ledger.tsv](../../research/aoti-offline/rate-work-ledger.tsv) | `5dd7c5ef243dbca64a566d3a5343a83b0e82f271` | `fc00d4d9fa66` |
| [RELATIVE-STEP-AUDIT.md](../../research/aoti-offline/RELATIVE-STEP-AUDIT.md) | `a43eed083b32c9dbd8ae4f5ce3bc4c79e7e7ea7d` | `fc00d4d9fa66` |
| [STEP-CANDIDATES.md](../../research/aoti-offline/STEP-CANDIDATES.md) | `4327cd36a6150d775b153b1b30eab361d058ebb5` | `fc00d4d9fa66` |

## Remaining reconciliation

The two source branches also differ from main in several already-present general native-reference tables and settings/UI documents. Those were deliberately left untouched: a separate row-level comparison is needed to preserve unique findings without regressing newer evidence. The historical branch snapshots contain additional code and validation tools, not included here. This pass does not establish full session-archive coverage or change the active Track B architecture. No new binary or capture analysis, no gameplay execution.

## Pass 20: shared native ledgers and reproducibility

Compared both original branch snapshots against main a2332c0a85750f23df24a081bf2bfd3a56a1f347, using exact complete TSV lines and stable identities (call-site VA for calls; owner/base/offset for fields). All schemas match. Counts exclude header.

| Table | Main before | Source A/B | Distinct historical rows | Exact existing | Appended | Historical differences kept out |
|---|---:|---:|---:|---:|---:|---:|
| calls.tsv | 270 | 348/385 | 385 | 249 | 136 | 0 |
| fields.tsv | 183 | 255/276 | 276 | 183 | 93 | 0 |
| slots.tsv | 55 | 34/34 | 34 | 34 | 0 | 0 |
| symbols.tsv | 282 | 268/268 | 268 | 268 | 0 | 0 |
| settings-coverage.tsv | 95 | 95/95 | 95 | 50 | 0 | 45 |

Appended 136 call edges and 93 object/global field descriptions with no key collisions against main or one another. Existing rows remain intact. Symbols and virtual slots were already complete supersets of both historical snapshots. Settings coverage has 45 changed rows at existing section/key identities, not 45 missing keys; the current richer cross-profile results take precedence and were not overwritten. Earlier detailed settings documents remain available in the pinned source trees. This is an archival union, not independent PE verification of every imported row.

Recovered the following eleven original Python research tools without changes. They inspect the original binary using local temporary files/objdump, perform model checks, or validate the archived ledger. The ledger verifier's explicit refresh option writes generated status; do not use that option merely to inspect. No native runtime adapter or experimental hook implementation is restored. Compiler-dependent candidate-adapter verifiers remain in their pinned branches.

- [audit_integer_rate.py](../../research/aoti-offline/audit_integer_rate.py)
- [audit_integer_steps.py](../../research/aoti-offline/audit_integer_steps.py)
- [audit_motion_scale.py](../../research/aoti-offline/audit_motion_scale.py)
- [audit_movement_steps.py](../../research/aoti-offline/audit_movement_steps.py)
- [audit_reciprocal.py](../../research/aoti-offline/audit_reciprocal.py)
- [audit_relative.py](../../research/aoti-offline/audit_relative.py)
- [verify_native_rate_inputs.py](../../research/aoti-offline/verify_native_rate_inputs.py)
- [verify_native_rate_periods.py](../../research/aoti-offline/verify_native_rate_periods.py)
- [verify_native_rates.py](../../research/aoti-offline/verify_native_rates.py)
- [verify_rate_ledger.py](../../research/aoti-offline/verify_rate_ledger.py)
- [verify_actor_age.py](../../research/aoti-offline/verify_actor_age.py)

No tool was executed in this pass: source and blob identities were checked, but original executable archive not available through the current Library title lookup. This is a restoration of historical evidence and reproducibility tools, not new runtime validation.

## Pass 22 verification follow-up

After pass 20 the original executable archive was successfully materialized through its Library identity. Independent read-only PE-section inspection of every newly appended call-table row confirms **136/136** direct rel32 edges in executable sections (133 E8 calls and three E9 jumps). Pinned reference size 6,051,328, SHA-256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32. Local verification input (upper-case 8-digit site, space, 8-digit target, space, call/jmp, LF in append order) SHA-256 c94e1c758ea52558bd0173939261c1a84a8f5ce5afe1d9b8c2c311710333e416. Re-fetched both merged ledgers: calls 406 and fields 276, exact row union of main-before and the two historical snapshots, no missing, unexpected or duplicate rows. The field roles remain historical semantic annotations, not newly established by the call-byte check; the eleven restored tools were not rerun.
