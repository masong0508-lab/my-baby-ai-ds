# Hand, room and live touchscreen optimization — 2026-12-01

Base: cfd3baf1a79214919cb82d3c95c504f7d38ad1fd, standard DS and BlocksDS all 11 jobs passed. Preserve the complete release and all original test gates.

- Hands: 198 to 22 fixed-point coordinate conversions, 57 to 5 palette calculations per hand; both real triangle caps and the original middle strip remain, including 66 submitted vertices and 24 polygons.
- Room boxes: 72 to 6 conversions; floor contacts: 36 to 9 conversions. Identical vertex order, coordinates, shading and geometry counts, no persistent cache allocation.
- Diaper Dash: repaint only the changed eight-pixel-high progress strip. Preserve clipped corner background with four saved pixels; erase cursor only on changed visible width. No change to stage, timer, touch, feedback or animation cadence.
- Local focused C extractions: previous code reproduced operation-count failures; optimized code passed 1,000 fixtures per mesh and 10,201 progress transitions with full pixel comparisons, both normally and under UBSan. Full repository checkout and DS SDK are unavailable locally; the complete host, sanitizer and native tests must pass on exact-main CI. The repository geometry fixture checks the mixed hand primitive sequence and packed FIFO payloads; UI fixture checks reset, saturation and virtual cursor restoration. Operation counts are not FPS measurements.
- Do not merge PR #77 or replace newer files with historic branches. No changes to build workflows.
