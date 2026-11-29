# Reuse native facial mesh coordinates

## Intent and starting point

Continue the owner's rendering optimization work directly from verified
`main` at `c6878796f7f6b9bdd410c3b83cec8f0c78873c70`. Preserve the complete
PR #96/#97 release and the subsequent packed ellipsoid and cursor fixes.
Both workflows and all eleven jobs passed at this starting revision, and
the unchanged local host suite passes.

## Approach

Keep the existing C renderer, meshes and interfaces. Within each native
`face_oval` draw, convert the center, edge depth and eight rim X/Y pairs
once. This reduces fixed-point conversions from 72 to 20. Pack its center
and edge colors once each, preserving the existing color-command deduplication.
Within each native `soft_head` draw, convert the pole center, two nonzero
rings and six heights once, reducing conversions from 390 to 56. Emit through
the existing `room_fifo_vertex16` function in the original order.

These are implementation choices under the owner's continuing optimization
authorization. An open-eyed baby uses thirteen ovals and two rounded meshes:
the targeted draws go from 1,716 to 372 coordinate conversions per frame.
These operation counts are not measurements of elapsed time or FPS.

## Alternatives considered

Additional whole-mesh caching would require new cache state and invalidation
rules. Incremental UI bands or Diaper Dash patches would affect a separate
renderer. The selected per-draw reuse removes repeated work with no new
persistent state and allows direct comparison of every emitted vertex.

## Constraints and proof

- Preserve coordinate arithmetic order and truncation, signed 16-bit FIFO
  packing, primitive boundaries, vertex order, colors and inherited color.
- Keep the host floating-coordinate and disabled-FIFO paths unquantized.
- Preserve frame counters, camera transforms, animation cadence, gameplay,
  saves, all four care previews, native tests and both workflow files.
- Retain baseline `e3c98231d30ad7e4eacd944fcf93b47918cfc04e` and PR #97
  merge `a977423181eeb544e50dd1d3056b234ce94b8a3e` in main ancestry.
  Do not merge the failed-recognition PR #77 or delete superseded branches.
- Extend the existing ARM9 geometry test with independent original-equation
  oracles, matching and unknown initial colors, signed/fractional coordinates,
  partial-eye apertures and saturated palettes. Inspect both immediate and
  recorded FIFO output. Prove the old conversion counts fail first.
- Run the shared host and sanitizer tests, obtain independent review, then
  publish with an expected-main-head guard and no force update.
- Deliver only actual artifacts from two successful new main workflows and
  all eleven jobs. Verify exact source, ROM bounds/CRCs, ZIP integrity and
  SHA256; include native emulator FPS evidence with its proper limitations.
