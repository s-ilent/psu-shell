# Job/class status scaling

Refs #1. TStatusDispJob uses the common status graphics dispatcher but its own update, text and graphics pages. The old status whitelist omitted its project. The exact native CSD receipt now admits only the Job primary/wrapper pair, matching project, anchor 1, no offset bypass, zero flags and nonlogical canvas. Existing owner kind 30 is reused for CSD and deferred text. The synchronous specialized graphics method selects Job low-atlas IDs (0..24,371,372) without widening the ordinary/ability whitelist. The existing menu batch handles only Job high-atlas IDs 1095..1099, retaining the default clip sentinel; low records remain native until sidecar consumption. Three existing format-1 raw quad sites use the same transform only inside the Job graphics scope. No new renderer, settings, dependencies or raw draw patches. Two checked virtual pointer writes at 8BE360 and 8BE364.

| Native role | Offline | Earlier online reference |
|---|---|---|
| Primary / wrapper | 8BE20C / 8BE204 | 8A6FC4 / 8A6FBC |
| Update / CSD return | 5B6A90 / 5B6B1F | 5B7590 / 5B761F |
| Text / graphics | 5B6DD0 / 5B78B0 | 5B78D0 / 5B83B0 |
| Text page helpers | 5B6DF0 / 5B71D0 | 5B78F0 / 5B7CD0 |
| Graphics page helpers | 5B78D0 / 5B7CD0 | 5B83D0 / 5B87D0 |
| Shared bar helper | 575960 | 576210 |
| Three raw sites | 5759E3 / 575A86 / 575B26 | 576293 / 576336 / 5763D6 |
| 448-byte class icon table | 88B6B8 | 8741F8 |

Native verifier tests/test_job_status.py passes for both pinned binaries: RTTI pair, five slots, twelve call edges, seven inline copies, identical complete icon table. Offline checks 51 spans / 1088 guard bytes. Earlier online is reference only. Player status already has 31 explicit direct text producers; no changes to Player, shop/search/terminal or other status owners.

## Local gates

- Actual owner harness GCC and Clang ASan/UBSan: 1,692 Job panel/text/three bar layer and rejection cases each across eleven resolutions and 50–100% scale. Earlier owner tests pass. Raw bar outside Job scope retains original vertices. Corrected sorted test site array and added logical field to synthetic row Project; row fixture rerun, 111,211 checks each compiler.
- Actual icon sidecar and high-atlas mapping harness 64,055,151 checks each GCC and Clang sanitizer: all IDs 0..2001, two clips, batch reuse, default clip and adjacent records. New Job ID cases at 4K; existing status matrix covers eleven resolutions. High-atlas mapping helper tested; full native menu batch routing inspected, not executed in native game.
- Relocated full installer 65,536 mixed, 1,152 HighFPS, 64 camera plans PASS. 1088 preflight and 1088 late guard mutations; six rollback faults restore bytes and protections. Earlier row/status/compare gates pass. 557 lean writes / 1849 spans, 598 frontend writes / 1951 spans. Exact manifest counts 395 default / 412 all / 394 UI. Sampled/full manifests byte-identical: SHA256 37dd3ba515fa4a723f1fc7717e820173e3e51ffb55fd26dfc3a50000ac8091d4 / 6c11a4020d7139885df8f18cb0be5a7d58329d58b6233a8b2b029ea8e3aa5eee. Claim overlap tests pass.
- Final lean and ImGui x86 builds pass in equivalent E42 production layout, pre-existing include warning. Lean 989696 bytes SHA256 cc735744d6116a64f3b54c4f805590e5b3cb44b4cc7de9d1d2d7a712700e8781; ImGui 2235904 bytes SHA256 b3cb658bc36bf47b271533751a790db8a2f94f82da6d6db0bba2a04ab6b656cc. All seventeen modified code/test/claim blobs exact against local files.
- Full E43 build-script relink not done; no Windows visual acceptance, PSUC/original PSU runtime admission or new package. Verify both pages, selected/unselected classes, rank overlays, three bar layers, clipping, and repeated reopen at 720p, 4K and ultrawide scales. Track E owns integrated package and #154 coordination.
