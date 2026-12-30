# Early deferred-font provenance audit (v0.8/v0.9)

Archive recovery pass 11, 2026-12-16. Source: PSU-Codex-handoff.zip member evidence/logs/v0.8-v0.9-latest.txt, 172186 bytes, SHA256 e1fc0459df59aea4ea56bb7b83791a154d651408c49f62d4abed95ea29411ef7. Parsed locally from the recovered archive. All 201 decoded lines of the standalone v0.8.txt match the first 201 lines of this combined capture exactly. Do not count it separately. The remaining 858 lines begin with the v0.9 hud-font profile header.

See [native font pipeline](../../research/aoti-offline/FONT.md), [early native-control comparison](archive-native-control-ui-reference.md), and [later UI owner traces](archive-ui-runtime-owners.md). These are diagnostic samples from an obsolete adapter, not exhaustive stock game glyph submissions or current font scale policy.

## Recorded provenance

v0.9: 636 glyph records, 49 enqueue records, 68 CSD vertex records, 27 CSD canvas records, 27 raw vertex records, 13 project draw records. Both glyph sites occur exactly 318 times. All glyph and enqueue records identify the same enqueue call site, 004B874E. Fresh read-only inspection of the pinned PE confirms bytes E8 BD E7 FF FF at that call, targeting 004B6F10. The historical glyph records group into exactly 49 distinct (origin_return, outer_return, enqueue) keys. All 49 enqueue keys correspond to a glyph group.

- 432 glyph records use the common wrapper origin 005672EF; the remaining 204 span 17 direct origins, 12 records each.
- All 204 direct-origin records have outer_return zero; the common wrapper records have 32 distinct nonzero outer returns.
- 588 glyph records logged scaled=0, transform=0; 36 scaled=1, transform=6; 12 scaled=1, transform=7. Four provenance groups were scaled; this is not a coverage fraction of actual glyphs rendered.

Freshly checked every recorded return address against the original PE (SHA256 97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32). The five bytes at each nonzero return minus five are a direct E8 rel32 call whose target was decoded. All 18 distinct origins call 004B8090. All 32 nonzero outer returns call 005672A0. This corroborates the existing native text wrapper and layout analysis with concrete historical provenance. It is not a complete call census or proof that a particular UI screen owns every use of a call site.

Direct layout return addresses besides 005672EF (all outer_return zero, 12 sampled glyph records each):

| Return VA | Historical scaled samples |
|---|---:|
| 005AF1E9 | 12 |
| 005AF2B6 | 12 |
| 005AF408 | 12 |
| 005BCCFE | 0 |
| 005BCE36 | 0 |
| 005BCF0E | 0 |
| 005BCFAD | 0 |
| 005BD088 | 0 |
| 005BD14F | 0 |
| 005BD216 | 0 |
| 005BD2DD | 0 |
| 005BD3A4 | 0 |
| 005BD46B | 0 |
| 005BD532 | 0 |
| 005BD608 | 0 |
| 005BD70C | 0 |
| 005BD7D5 | 0 |

Nonzero outer returns, all from common origin 005672EF: 00567333, 0056738B, 0056F0E2, 0057668F, 0057BDA5, 005910DF, 00593789, 005B1829, 005B189A, 005B4211, 005B4249, 005B4276, 005B42A2, 005B42FC, 005B4348, 005BC1D1, 005BC223, 005BC2CF, 005BC3AB, 005BC457, 005BC595, 005BC638, 005BC6DB, 005BC77E, 005BC821, 005BC8C4, 005BC967, 005BCA0A, 005BCAAA, 005BCB4D, 005BCBF0, 005C8FE2. All have 12 glyph samples except 0057668F (24) and 0057BDA5 (48). Only 0056F0E2 has scaled samples (12). These are sampled provenance keys, not independently instantiated owners.

Decoded float32 source bounds give height 17 pixels for all samples except the groups with outer returns 00593789 and 0056F0E2, both height 13 pixels (12 samples each). Heights are computed from logged bounds, not measured display glyph heights. The historical adapter can classify one group for scaling while another has the same recorded height and remains unchanged. Therefore height or the common enqueue site alone cannot identify layout domain. No inference of the final visual scale from the logged pre-transform geometry.

The current font-calls.tsv, calls.tsv, FONT.md and aoti-offline-symbols.tsv were checked for the known native boundaries. Existing producer-level semantics remain canonical; this note preserves additional historical sampled origins and verification, not a new font implementation.

No raw log, screenshots, proprietary assets, or executable bytes committed. No fresh gameplay or build.
