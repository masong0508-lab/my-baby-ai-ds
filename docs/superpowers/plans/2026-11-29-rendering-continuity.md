# Rendering efficiency and main-branch continuity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Deliver bounded renderer optimizations and correct diagnostic cursor restoration directly on current main, with source-matched ROMs.

**Architecture:** Reuse per-draw fixed-point coordinates through the existing native geometry emitter. Retain the existing virtual-cursor saved-background design, fixing incremental diagnostics ordering and omitting untouched cursor pixels.

**Tech Stack:** C11, devkitPro/libnds, BlocksDS, Python host/native DeSmuME tests, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-11-29-rendering-continuity-design.md`

## Global Constraints

- Continue from `a977423181eeb544e50dd1d3056b234ce94b8a3e` on `main`, retaining PR #96/#97 and baseline `e3c98231d30ad7e4eacd944fcf93b47918cfc04e`.
- No force push, branch deletion, old-source replacement, weakened tests, changed saves, visual reduction or new gameplay behavior.
- Retain the failed-recognition PR #77 separately.
- Exact-source standard DS and BlocksDS builds and all eleven jobs must pass before delivering this update's ROMs.

## Review Focus

- Float truncation and signed packing must match the original DS conversion.
- Native FIFO recording and replay must preserve vertex/color order and cache boundaries.
- Parked and clipped cursors must restore the newest background, including staging transitions.
- Unchanged diagnostic input must remain a no-op; changed telemetry must repaint accurately.
- A concurrent remote update must be incorporated without overwriting newer work.

### Task 1: Reuse packed ellipsoid coordinates

**Files:** `source/world.c`, `tests/stubs/nds.h` or a dedicated native test shim, a focused native geometry test, `tests/run.sh`.

**Interfaces:** Keep public world APIs unchanged. Add an internal fixed-point vertex emitter used by `room_fifo_vertex` and the native `ellipse` path.

- [ ] Add a host-native test comparing all 54 emitted ellipsoid vertices, primitive boundaries and inherited colors with independent original equations; include negative and nontrivial centers, radii and ambient values.
- [ ] Instrument native float conversions and demonstrate the existing 162 conversions per ellipsoid exceed the desired 22, while equivalence passes.
- [ ] Convert eight X, eight Z, four Y and two center coordinates once per ellipsoid using the original arithmetic grouping; share emission with FIFO recording. Preserve the unquantized host topology path.
- [ ] Verify the focused test and existing full host suite. Keep all test-only instrumentation in test shims.
- [ ] Review the diff and record actual test evidence before integration.

### Task 2: Preserve diagnostic pixels under the virtual cursor

**Files:** `source/ui.c`, `tests/test_ui.c`.

**Interfaces:** Preserve `ui_virtual_cursor_update` and `ui_touch_diag_update` signatures and the current cursor silhouette, colors and final-pass ordering.

- [ ] Add full-framebuffer comparisons for changed VERTS/POLYS and touch telemetry underneath a parked/moved cursor, including clipping and a staging copy/rebind. Reproduce the stale-background failure first.
- [ ] Erase the saved cursor before a diagnostic patch changes pixels, preserving the no-op path for unchanged diagnostics.
- [ ] Save, paint and restore only the cursor's painted footprint; compare every cursor pixel against an independent original silhouette for both pressed states and screen edges.
- [ ] Run the focused UI test and existing host/sanitizer suite; review the diff.

### Task 3: Publish from main and deliver the exact revision

**Files:** `AGENTS.md`, continuity documentation; source-matched release artifacts outside the repository.

- [ ] Record the owner's direct-to-main development policy and the audited PR dispositions.
- [ ] Independently review the combined diff, run required verification, recheck remote main and make a normal fast-forward push.
- [ ] Inspect both push workflows and all eleven jobs for the exact pushed SHA; investigate genuine failures without weakening checks.
- [ ] Verify remote source, retrieve the exact run's standard and BlocksDS game/legacy archives and native FPS evidence, validate integrity and package ZIP/direct ROMs with SHA256 provenance.
