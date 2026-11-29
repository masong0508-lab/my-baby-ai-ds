# Content preservation and release continuity — 2026-11-28

## Baseline

The checked main branch was `e3c98231d30ad7e4eacd944fcf93b47918cfc04e`, with zero differences from the last merged release. Its tested source was `55614eea95e7a88bc608b51078b8066ae98f571b` (PR #96, all 11 jobs passed). The previous PR #95 arcade replay and practice work is in the release ancestry. No reset, force push, branch deletion, or replacement with an older ROM is part of this audit.

## Outstanding PR reconciliation

| Original PR | Original head | Disposition |
| --- | --- | --- |
| #88 Nursery Lullaby / Peekaboo | fa7db29ec2dc5be98fd2e7a730c67390e67c2cca | Integrated by #91; confirmed added gameplay, tests, art and audio in main. Closed duplicate without deleting branch. |
| #89 Reliefs, teddy, quilt and raster pass | 7e9619a1d94a6665adb9e51e950fc6047dc1984e | Integrated by #91; later ring caching and aligned word bitmap fills supersede the old implementations. Closed duplicate without deleting branch. |
| #92 Static room batching | 67e19de6aa405e51f991ad446ebd612b547192e7 | Integrated by #94; all added patch lines located in main. #96 builds on it with FIFO caching. Closed duplicate without deleting branch. |
| #77 Quiet microphone experiment | f5bf5575a286a30553445c650aabc5bbb252d370 | Intentionally not shipped: lower thresholds improved capture but reduced original-volume correct results from 3 to 2, added one wrong known match and five unknown accepted matches across both volumes. Original branch/PR retained. The stable capture code, corpus benchmark and its stronger acceptance gate remain in main. See VOICE_MIC_MILESTONE.md. |

Older closed-unmerged #28 and #33 are superseded graphics/cinematic revisions: their documentation, native and host tests and newer versions of the split egg, nursery background and camera sequence remain in the latest release. #44 was expressly a diagnostic-only plain dresser replacement, not a release feature; its simplified dresser must not be restored. Original source commits remain accessible in those PRs.

## Measured release reference

PR #96, native DeSmuME frame submissions per emulated DS second: nursery 58.8, room 57.8, toybox 58.5, arcade menu 58.7, Diaper Dash 58.8, Talk 59.5, WARDEN 59.6, microphone lab 59.5, album 59.9 (scene averages; not physical hardware FPS). Evidence: [native touch job](https://github.com/masong0508-lab/my-baby-ai-ds/actions/runs/46099014696/job/140837122721).

## Next release gate

- Continue from verified main, not an older side branch. Confirm the candidate contains the complete baseline and main has not gained independent changes.
- Preserve all sixteen arcade cabinets, three practice modes, replay records, care activities, typed and microphone learning, WARDEN, endings, album, animation and save compatibility.
- Static cabinet timer-only draws must match full redraw pixels; motion-intensive cabinets and garden retain their previous cadence. Native options preview must cycle all four care gestures with no currency change, and reduced-motion controls must work.
- Both exact-head standard and BlocksDS workflows and all eleven jobs must pass. Archive actual source-matched ROM variants and record their hashes and FPS. A failed experiment remains accessible but cannot supersede a verified release.

This is a targeted reconciliation of all four initially open PRs and the older closed-unmerged PRs, not an exhaustive byte audit of every historic branch or every possible gameplay state.
