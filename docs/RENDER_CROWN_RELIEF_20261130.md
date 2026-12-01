# Crown and decoration rendering pass — 2026-11-30

Base: 35ccc4ebf53c3d2e88ed696ba4a87580a41edff2. Preserve all previous release content, workflows, and recognition gates. Only hair_cap and decor_relief change production behavior at the geometry submission implementation level; float expressions, vertex order, color order, primitive boundaries, animation and counters remain unchanged.

- Hair crown: 234 to 89 fixed-point conversions per draw, 78 vertices and 36 polygons retained.
- Raised relief: 108 to 28 conversions, 36 to 6 palette calculations, 36 vertices and 12 polygons retained.
- Focused C extraction of the original helpers failed the new operation-count assertions while matching independent geometry oracles. Optimized helpers passed 1,000 fixture pairs under normal compilation and UBSan. The local environment could not clone the repository; full host suite and exact-revision native CI are required before declaring release ready. Extended the existing ARM9 geometry fixture to check immediate and recorded FIFO output for both helpers.
- These are operation counts, not FPS measurements. No runtime state or persistent allocation is introduced. Do not use older ROMs as a replacement for this candidate.
