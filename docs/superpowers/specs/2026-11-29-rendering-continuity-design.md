# Rendering efficiency and main-branch continuity

## Intent

Continue Baby AI from the complete PR #97 release and make current `main`
the source of future work, as the owner requested on 2026-11-29. Preserve
gameplay, animation cadence, presentation, save formats and all release gates.

## Verified starting point

`main` is `a977423181eeb544e50dd1d3056b234ce94b8a3e`. Its tree matches
tested PR #97 head `36e73b76a3e074e062d71fac06d26033d08f2237`. It contains
PR #96 merge `e3c98231d30ad7e4eacd944fcf93b47918cfc04e`. Both exact-main
workflows and all eleven jobs passed. Only PR #77 remains open: an
intentionally retained microphone experiment whose recognition gate failed.
PRs #88/#89/#92 were superseded and their original branches still exist.

## Approach

Use the existing C renderer and tests. Reuse fixed-point ellipsoid
coordinates within a draw, keeping the exact original conversion and
arithmetic order. This avoids repeated conversions without changing
polygons, shading, transforms, caches, buffers or refresh cadence.

Repair diagnostic patches underneath the virtual cursor. The incremental
diagnostics path must erase a saved cursor before changing its background;
the existing final cursor pass restores it. Save and restore only the
cursor's painted pixels if exact framebuffer comparisons confirm equivalence.

Other considered approaches were caching additional complete meshes and
incremental Garden painting. Those require broader cache or redraw-state
changes; they remain separate future work. These implementation choices are
the implementer's bounded choices under the owner's ongoing optimization
authorization, not new feature requests.

## Constraints

- Work on current `main`; publish normal fast-forward commits and recheck the
  remote head before pushing. Reconcile concurrent changes instead of force
  pushing or replacing files from older branches.
- Preserve PR #96/#97, all sixteen cabinets, three practice modes, four care
  previews, save compatibility, native tests and the release continuity audit.
- Preserve the microphone experiment and superseded branches; never merge
  failed recognition work or weaken a gate to clear the PR list.
- Keep the existing 60 Hz target, geometry, colors and animation timings.
- Do not claim FPS gains from operation counts. Report native emulator FPS
  only from artifacts built at this pass's exact source revision.
- Release only after both workflows and all eleven jobs pass at that exact
  revision. Verify ROM section bounds, header/banner CRCs, SHA256 and ZIP
  integrity, then deliver actual new ROMs.

## Verification

The unchanged host suite establishes the baseline. New renderer tests compare
fixed-point geometry and colors against the original equations and count
conversions. Cursor tests compare complete framebuffers after parked/moving
cursor updates and clipping, including diagnostics updates. Run host tests,
sanitizers and the existing native CI gates without weakening checks.
