# Baby AI development and release continuity

## Owner's development policy — 2026-11-29

Build future improvements on the latest `main` and push verified changes
directly to `main`. Do not create a new feature branch or pull request unless
the owner asks for one or repository protection requires it. Before pushing,
fetch the current remote head; incorporate concurrent changes and revalidate.
Use normal fast-forward pushes, never resets or force pushes to replace main.

## Preserve integrated work

The PR #97 release merged as `a977423181eeb544e50dd1d3056b234ce94b8a3e`
from tested head `36e73b76a3e074e062d71fac06d26033d08f2237`. Its baseline
is PR #96 merge `e3c98231d30ad7e4eacd944fcf93b47918cfc04e`.
Preserve the 60 Hz work, static cabinet redraw optimization, all four care
previews, native tests, release continuity audit and all existing game content.
Read `docs/RELEASE_CONTINUITY_20261128.md` before reconciling old PRs.

PRs #88 and #89 were superseded by #91; #92 was superseded by #94. They
were closed without branch deletion. Preserve those branches. PR #77 is an
intentionally retained non-release microphone experiment. Its failed
recognition gates mean it must not be merged until a new candidate genuinely
passes them. An open experimental PR is not a missing shipped feature.

## Verification and delivery

Run `sh tests/run.sh` for relevant changes and preserve the same test list in
sanitizer runs. Both standard DS and BlocksDS workflows and all eleven jobs
must pass on the exact release revision. Investigate failures; never weaken
checks, remove content, reduce animation cadence or restore older files merely
to obtain a green build.

Before delivering a ROM, verify the remote source and exact workflow SHA.
Download that revision's actual standard DS, BlocksDS and compatibility
artifacts. Validate NDS headers and ARM ranges, applicable banner/header CRCs,
SHA256 and ZIP integrity. Include provenance and measured FPS where available;
label emulated submission FPS distinctly from physical hardware results.
Never substitute an older ROM for a newer source update.
