# Fixed body and head display lists — 2026-12-02

Base: 39b35a324e0ed08c57f0249ec20c5783c8ec9d8a. Both build workflows and all eleven jobs passed; previous Room average 59.0 FPS (57.8 low) in DeSmuME. Larger fixed model groups are the next CPU-side target, not a reduction in GPU polygon count.

- Lower body: 278 vertices, 122 polygons, 17 original primitive batches.
- Head base: 412 vertices, 175 polygons, 20 original primitive batches.
- Keep both under their existing parent transforms; breathing torso, eyes, blink, gaze, expressions, speech and limb transforms remain live. Exact previous shape calls were moved unchanged. No alterations to gameplay, saves, UI, geometry count, or animation cadence.
- Two bounded aligned display-list buffers, 1,024 and 1,536 words (10 KiB plus metadata); original recorder invalidates on ambient change and immediately draws on a miss or overflow.
- Isolated host cache-control harness: uncached version fails warm-replay requirement; cached version passes eight paired draws across four ambient states, including UBSan. This harness models geometry counts, not the actual full renderer. Extended repository ARM9 regression fixture independently checks original equations for every vertex, shade, primitive boundary, cold capture and warm FIFO replay. Full integrated suite and exact-main native CI remain required.
- Do not merge the failed-recognition PR #77, remove previous work, or claim FPS improvement from operation counts alone.
