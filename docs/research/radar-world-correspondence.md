# F13 — Radar and projected world-marker native correspondence

Part of #82 / #129. Read-only comparison of pinned offline and supplied PSUC revision images. The current common policy in modules/radar.inc and modules/world_marker.inc is not modified.

| Native role | Offline | PSUC |
|---|---|---|
| Projected marker builder | 59ACA0 | 5ABB80 |
| Marker producer | 59AF20 | 5ABE00 |
| Radar frame update | 59E190 | 5AF180 |
| Large camera setter | 5D4A80 | 5E77A0 |
| Small camera setter | 5D4B00 | 5E7820 |
| Depth-clear viewport routine | 5D52C0 | 5E7E90 |
| Camera cache rebuild | 489AE0 | 48CB90 |
| Large-map icon drawing | 5D3B30 | 5E6840 |
| Manager vtable | 8BB5EC | 8D7184 |
| Frame vtable | 8BB904 | 8D749C |
| Camera wrapper vtable | 8ACB94 | 8C76BC |
| Camera core vtable | 8ACB9C | 8C76C4 |
| Main menu radar vtable | 8C2CB8 | 8DEA80 |
| Manager global | D5E848 | B9E458 |
| Frame global | D5E850 | B9E460 |
| Camera slot 7 | D50F4C | B8EAF4 |
| Mode global | 93FE90 | 962CF8 |
| Icon queue global | D5E8B8 | B9E4D0 |

Eight complete body pairs retain instruction boundaries and bytes except explicitly verified rel32 calls and relocated absolute operands. The 108-byte camera rebuild is byte-identical, including relative calls to the two relocated helpers. The two marker bodies preserve all seven direct call positions and argument construction. The caller displacement is 10EE0h, specific to these bodies, not a universal executable offset. Original marker cdecl stack extent fields and offset argument remain structurally compatible. All five RTTI identities per build verified; frame +4 and radar menu +8 slots checked.

The frame retains its +ACh rectangle and +38h base rectangle; the manager retains +88h frame and +94h flags, and published globals are set and cleared through corresponding native instruction spans. Both camera setters write +120h through +12Ch and set dirty bit 2 at +130h. Five 48-byte mode-table windows (modes 23–28) and twelve scalar constants match exactly. The viewport function retains the first SetViewport, Clear, and restoring SetViewport sequence; only the first is the existing policy's intended boundary. Large-map icon batching retains its 255-record bound and record copy layout.

Reproduce:

    python research/compatibility/verify_radar_world.py --offline /local/PsuIlluminusOff.exe --psuc /local/PSUC.exe

Local exact module run against actual pinned files with minimal PE reader and GNU objdump: 774 paired instructions, 29 direct call pairs, 50 relocated absolute operand occurrences, 7/7 marker edges, 10 RTTI owner identities; 6796/6796 one-byte mutation injections into the exact code/data/owner receipts rejected. The mutation gate covers receipt bytes, not all RTTI or transitive callee bytes. No native process executed.

The camera-update body (5D4B80 / 5E78A0) is not equivalent: the alternate introduces additional helper calls, so the projection-update wrapper's complete dependency closure still needs review. The post-update call and tail edge are located (5D45C7 / 5E72C7), but no runtime admission is made. Further review needed for camera rebuild helpers, marker projection consumers, and icon queue lifetime. Broader UI claim audit not rerun; no new UI hooks, no complete installer test or Windows build.
