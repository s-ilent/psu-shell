# Native network storage and SERVERSAVE

Scope #44. Follow-up to SETTINGS-SAVE-STORAGE.md, comparing exact owner-supplied offline and online-named AOTI executables. All addresses are preferred-image VAs specific to the indicated file. No live connection, game execution, endpoint validation, credentials, save modification or patch. The network backend is a real class/interface path, but the supplied executable names do not establish retail provenance.

## Storage selector and actual settings propagation

| Identity | Offline | Online-named |
|---|---|---|
| SHA-256 | 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32 | 7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd |
| SERVERSAVE config DWORD | 0xA6AAC0 | 0xA4F168 |
| Runtime record base | 0x9A3AEC | 0x992F84 |
| SERVERSAVE runtime byte (+6) | 0x9A3AF2 | 0x992F8A |
| Separate storage selector byte | 0xD5E9B5 | 0xB64BD5 |
| Direct zero assignments (instruction VAs) | 0x4648C0, 0x4663BF | 0x464FC0, 0x46696F |
| Network event primary vtable | 0x8C2F1C | 0x8ABCD4 |
| Common task selector | 0x5DB413 | 0x5DBEB3 |
| Storage constructor | 0x5D8610 | 0x5D90B0 |

PsuIlluminus.exe and PsuIlluminus_Clementine.exe are byte-identical in the supplied ZIP. The online-named PE has nonstandard unnamed sections and import placement; do not assume its full runtime identity or that it is an unmodified retail online binary. The specified file-backed instructions and RTTI are readable and verified, but this is not a new supported plugin profile.

Offline config reader 0x758838 stores default 0 at 0x75883E; signed normalization at 0x75910B..0x75915F clamps 0..1. 0x476E0C supplies ESI=0x9A3AEC to 0x5CB560, and 0x5CB752..0x5CB75F copies the normalized boolean to byte +6. Online-named reader 0x743F28 calls its integer reader with default 0, key literal SERVERSAVE at 0x8410D0 and system section, stores at 0x743F37. The signed clamp at 0x743B0F..0x743B26 uses the same 0..1 policy. 0x476BFC..0x476C01 supplies ESI=0x992F84 to 0x5CC000, and 0x5CC1F2..0x5CC1FF performs the corresponding byte copy. In neither first file-backed code section does the runtime byte appear as an absolute address literal. This does not exclude relative access.

The storage selector is separate. The offline common task constructor normalizes global byte 0xD5E9B5 != 0 at 0x5DB413..0x5DB41E and passes the boolean as the second stack argument to 0x5D8610 at 0x5DB476. Online-named counterpart 0x5DBEB3..0x5DBF16 does the same with its own global. In each build, the first file-backed code section contains exactly 24 raw address occurrences of this selector: two MOV byte-immediate stores of zero, 22 read/compare encodings. The verified direct stores appear in two task-start contexts (offline 0x4648C0 before 0x5DA220; 0x4663BF before 0x4655F0). No direct set-to-one site or direct SERVERSAVE-to-selector edge has been found. The scan is bounded to the specified code section and absolute operands, not a proof that all pointer-relative or dynamic writes are absent. Do not generalize this to authentic retail online behavior.

## Alternate backend (offline addresses)

The constructor 0x5D8610 uses EDX=destination, ECX=mode-related resource parameter, four stack args, RET 0x10. Second stack argument byte controls the branch at 0x5D868F/9E. Zero -> local backend 0x76D040; nonzero -> allocate 12-byte RTTI TMemoryCardNetworkStorageEvent (vtable 0x8C2F1C) at 0x5D86A0, initialize +4 state zero and +8 mode from fourth stack argument, retain it at storage owner +8. Clear active callback pointer 0xD5E9B8 and callback slots 0xD5DDD0/0xD5DDD8. 0x5D86F2 passes size 0x100000 (1 MiB) and event pointer to 0x76CFA0 (thiscall RET 8); local branch passes resource value and optional directory. The wrapper's +8 mode starts at 2, becomes 0 for network (separate +4 backend pointer), 1 for local (+0 pointer). Do not confuse the backend enum with the global boolean's polarity. 0x76CFA0 allocates 0x2C-byte backend; 0x76CFFF calls 0x775C10 (thiscall two stack args, RET 8).

Network backend allocates a 32-byte-aligned buffer of requested size with 0x7537B0, zeroes it if allocation succeeds, constructs a 0x14-byte stream-like owner via 0x765340, records buffer +0x24, stream +0x20 and event +0x28. Current/requested state +0/+4, error +8, requested payload fields +0x14/+0x18. 0x775DA0 (thiscall, plain RET) transitions requested state and dispatches 2/3/4/5/6/7 via 0x775E2C. 0x76D150 dispatches the per-update calls according to mode; 0x76D17F -> network 0x775DA0, 0x76D195 -> local 0x75D0E0. Network write request 0x775EF0 and rewrite request 0x775FF0 set state 2 or 5 and copy payload into the intermediate stream; 0x775FB0 requests read state 4. Each requires current and requested state 1. States 3/6/7 go through immediate success helper 0x7762B0, rather than equivalent local file removal/existence/enumeration. State 5 delegates to 0x7760B0 through 0x776290. These are concrete dispatch boundaries, not evidence of successful server operations.

Network write processing 0x7760B0 invokes event virtual +4; read 0x776180 invokes slot +0. Event result 0 sets error 9 and requests idle, result 1 sets error 0 and requests idle, result 2 sets error 1 without that idle assignment, result 3 sets error 2 and requests idle. In read result 1 it resets stream and copies out requested bytes via 0x7762F0. Null event is handled separately. Event method +0 0x5D90D0 (one stack stream arg, RET 4) and +4 0x5D9230 (stream and extra arg, RET 8) have their own state field +4 and mode +8. Both use connection-related globals and helper checks. The read method registers the shared stream at 0xD5E9B8 and callback 0x5D9050 in one of two callback slots, then invokes 0x506A70 or 0x506BE0. These construct 0x2C-byte request records and pass them through the existing connection object's virtual dispatch when that object exists. The write method calls 0x506B20 or 0x5069B0 according to event mode and waits for completion flag/checks. Incoming handlers 0x506B00 and 0x506C70 forward a pointer/length pair to the corresponding registered callback. 0x5D9050 forwards data through stream slot +0x18 (four-byte fallback on zero length) and clears active stream. Event destruction 0x5D9090 clears active stream and both callback slots. This establishes asynchronous resource ownership and a network interface; wire schema, authentication, actual connection setup and server-side compatibility remain unverified. No request replay or live testing.

## Consequence

BACKUP_PATH is now established as the default local save directory. Network storage exists independently of it. SERVERSAVE remains a partially understood original key: parsed, clamped, copied, no demonstrated selection consumer. Do not expose it, force the selector or redirect storage. Further research should trace the runtime configuration base and indirect aliases, and the original mode-selection/task routing under an independently identified reference. The supplied online-named pair is a useful cross-build comparison but not a source of pristine original online behavior.

## Verification

Run `python3 research/aoti-offline/verify_network_storage.py /path/to/reference.zip`. Local PASS: 27 pinned instruction spans, 16 direct call edges, two RTTI identities, 48 selector operand sites with opcode classifications, two bounded runtime byte scans and exact online pair identity. Script Git blob cc5178a24485cf1b4922a55a94f65ff6cdb96eab. All checks are static, no network or native runtime execution. No game, app, INI or save changes.
