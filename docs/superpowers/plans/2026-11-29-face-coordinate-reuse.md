# Facial Coordinate Reuse Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Reduce repeated native coordinate and palette work while preserving the complete current release and exact rendered geometry.

**Architecture:** Reuse per-draw fixed-point coordinates in `face_oval` and `soft_head` through the existing FIFO-aware vertex emitter. Extend the existing native geometry fixture to verify both shapes without adding runtime state or public APIs.

**Tech Stack:** C11, devkitPro/libnds, BlocksDS, host geometry shims, DeSmuME, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-11-29-face-coordinate-reuse-design.md`

## Global Constraints

- Start from `c6878796f7f6b9bdd410c3b83cec8f0c78873c70` on current main; retain PR #96/#97 ancestry and all later fixes.
- No force pushes, new PRs, branch deletion, old-source replacement, weakened gates, visual reduction or changes to game/save/animation behavior.
- Preserve coordinate arithmetic, truncation, signed packing, vertex/color order, primitive boundaries and frame counters.
- Keep unquantized host/disabled-FIFO behavior and all existing ellipsoid tests.
- Both exact-main workflows and all eleven jobs must pass before new ROM delivery.

## Review Focus

- Fractional values at conversion boundaries must not move by one fixed-point unit; compare against the original arithmetic grouping.
- Negative X/Y/Z payloads must keep their low sixteen bits without contaminating adjacent packed fields.
- Partial blinks and small mouth apertures must keep all original triangles and shade transitions.
- Saturated or inherited matching colors must preserve both effective vertex colors and duplicate-command suppression.
- Recorded output must contain the same boundaries and payloads as immediate draws, including the last color used by subsequent geometry.

---

### Task 1: Reuse oval and rounded mesh coordinates

**Files:** Modify `source/world.c` and `tests/test_world_packed_geometry.c`; add this plan and its design. The existing shared `tests/run.sh` already runs the ARM9 test.

**Interfaces:** Keep `face_oval`, `soft_head`, public world APIs and `room_fifo_vertex16` signatures unchanged. Generalize the test's private expected-stream checks for one 24-vertex triangle batch and five 26-vertex strips, retaining the existing three 18-vertex ellipsoid strips.

- [x] Add independent original-equation vertex/color expectations for facial ovals and rounded meshes. Test signed and fractional coordinates, narrow apertures, palette clamp cases and matching/unknown initial colors in both immediate and recorded output. Count 20 conversions and two palette calculations per oval; 56 conversions per rounded mesh.
- [x] Compile and run the focused ARM9 test before production changes. Expected: original geometry checks pass, then operation-count failures report 72 instead of 20 and 390 instead of 56.
- [x] Convert shared coordinates once inside `ROOM_FIFO_CACHE` paths using original floating expressions. Reuse packed oval center/edge colors. Preserve existing floating paths and all draw boundaries/counters.
- [x] Compile and run the focused test again. Expected: every vertex, inherited color, FIFO payload and operation count passes, including all existing ellipsoid fixtures.
- [x] Run `sh tests/run.sh` and the same list with ASan/UBSan. Expected: all tests pass; investigate any environment restriction separately without changing CI flags.
- [x] Check the diff for source continuity, then commit only the intended files. Expected: production changes are confined to the two helpers, and no existing release files or gates are removed.

## Publication and delivery after independent review

- [ ] Recheck current remote main, reconcile concurrent updates if any, and publish a normal fast-forward update with the expected-head guard.
- [ ] Verify new main source and both exact-source workflows/all eleven jobs; investigate genuine failures within the existing release constraints.
- [ ] Download actual new standard DS, BlocksDS and compatibility artifacts and evidence. Run the release verifier; compare native FPS to the c6878796f7f6 release and report only measured results.
- [ ] Save the verified ZIP, all direct ROMs, provenance, hashes and reports; deliver durable working links.
