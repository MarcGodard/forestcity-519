---
type: Project State
title: GRIDLOCK '02 Fork State
description: Where this fork stands, its branches and remotes, how it is built, and what has and has not been verified.
tags: [gridlock, state, handoff, fork]
status: draft
generated:
  by: anthropic/claude-opus-5-5
  at: "2026-12-22T22:00:00-05:00"
sources:
  - id: readme
    resource: https://github.com/MarcGodard/gridlock-02/blob/main/README.md
    title: GRIDLOCK '02 README
  - id: origin
    resource: https://github.com/MarcGodard/gridlock-02
    title: origin repository (MarcGodard)
  - id: upstream
    resource: https://github.com/OminousIndustries/gridlock-02
    title: upstream repository (original publication)
---

# Current State

## Lineage

- **upstream** (OminousIndustries/gridlock-02): Bijan Bowen's original release,
  one commit with `gridlock.cpp` as a single file and the two screenshots. The
  game came from a Claude model test.
- **origin** (MarcGodard/gridlock-02): Marc Godard's fork. Split the program by
  its own sections into `src/`, added the Linux port (`linux/`, `Makefile`),
  off-screen screenshots (`GRIDLOCK_SHOTS`), and city packs from OpenStreetMap
  with London, Ontario as the first (`cities/london-on.city`). Many feature
  commits since then: seasons and snow, fences and hedges from city open data,
  real shop names, public buildings, divided roads, the tank, radio.
- **This working copy**: a clone of origin. On 2026-12-22 local `main` matched
  `origin/main` and was 54 commits ahead of `upstream/main`, with nothing on
  upstream that main lacked. The agent context (`AGENTS.md`, this bundle,
  `scripts/check_repo_context.py`, `make check`) was added that day and is
  not yet committed.

## Branches on origin (as of 2026-12-22)

| Branch | Relation to `main` | Notes |
|---|---|---|
| `look` | fully merged | visual work; merged into main repeatedly |
| `playtest` | fully merged, 45 behind | nothing left to bring over |
| `hills` | 2 ahead, 10 behind | bridges: piers, bank walls; not merged |

Re-check with `git fetch` before relying on these figures.

## Building and running

- macOS: the `clang++` line in the README (Cocoa, OpenGL, CoreText,
  CoreGraphics, AudioToolbox, zlib). Produces `./gridlock`, which Git ignores.
- Linux: `make` / `make run`; `make dev` is a quicker `-O1` build in
  `build/dev/`.
- `make check` runs the agent-context check and needs only `python3`.
  `pkg-config` is only called by the Linux link recipe, so the target works on
  macOS.
- City pipeline: `tools/city_fetch.py`, optional `tools/city_open.py`, then
  `uv run tools/city_bake.py <name>` (needs `uv`). Raw downloads go in the
  ignored `citydata/`.

## Verification limits

- There is no automated test suite. A successful build only shows that the code
  compiles; gameplay and visuals need a run or a `GRIDLOCK_SHOTS` take.
- The `gridlock` binary in the working copy on 2026-12-22 was built before the
  last commit (`dee16bf`), so it is stale. Rebuild before judging behavior.
- When the agent context was set up, no build or run was done; only
  `make check` was run.
- `GRIDLOCK_SHOTS` scripted runs are implemented in `linux/play.inc` and are
  Linux-only.

## Cautions

- Who decides what lands on origin, and whether this copy pushes there, is
  open; see [open questions](open-questions.md).
- `cities/london-on.city` is about 38 MB of baked, tracked output. A change to
  `tools/city_bake.py` (its `VERSION`) or to `src/city_pack.h` can require a
  rebake.

## Next step

No feature work is in progress in this copy. Start from the user's request,
using the [codebase map](codebase-map.md) to find the owning file.
