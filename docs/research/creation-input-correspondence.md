# F11 — Character-entry text caller correspondence

Part of #82 / #129. Read-only research on the pinned offline and supplied PSUC revision references. No changes to runtime hooks or feature admission.

All six entries of PSU_CREATE_INPUT_FONT_RETURNS now have manually reviewed counterparts, based on the four full paired caller bodies rather than independent local-context rankings.

| Offline return | PSUC return | Role evidence |
|---|---|---|
| 4C18C3 | 4C5AE3 | First text call; owner coordinates +628/+62C; text at +218 |
| 4C195F | 4C5B80 | Second call in the same body, followed by measurement/coordinate update |
| 4C1BB5 | 4C5DD5 | First call in alternate text body |
| 4C1C1D | 4C5E39 | Second call, conditional colour/selection calculation |
| 4C1D49 | 4C5F69 | Owner coordinates +630/+634, string +650, flag +67E |
| 4C1DF5 | 4C6015 | Owner coordinates +638/+63C, string +65E, flag +67F |

The native helper changes from EAX/ECX register inputs to EAX plus an additional argument on the stack. The offline caller's ECX text pointer becomes the optimized EAX pointer. All six call routes increase their caller cleanup by four bytes (including two combined cleanup spans following measurement). Helper remains caller-cleaned, with 0x50 local bytes and four preserved registers. The two internal layout returns move from 4B7984/4B7A4E to 4BAC16/4BACE0. Internal frame extensions retain 0xA8 (B) and 0xAC (main): 0x60 saved/local bytes + 0x44/0x48 outgoing bytes + 4-byte return.

Verified using actual disassembly and exact SHA-256 digests of five full body pairs (3,774 bytes total, all exits included), all six direct call pairs, six cleanup pairs, two internal layout call pairs and helper epilogues. Local execution of the exact receipt module against the supplied files (independent minimal PE reader) passed all six pairs. A read-only mutated-view test rejected all 3,774 individual body-byte mutations. No game process, native DLL, or changed executable was run.

The classifier audit now incorporates these six reviewed receipts and rejects duplicate destination claims. The prior 221/299 correspondence count would become 227/299 if all other classifications remain unchanged; the full integrated audit was not rerun in this batch. Original character-editor owner hierarchy and anchor validation remain outstanding; do not enable the UI feature on the basis of these receipts alone. No change to the 385-patch-site census, and no claim of runtime compatibility.
