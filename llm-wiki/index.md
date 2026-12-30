---
okf_version: "0.3"
title: Forest City Agent Context
description: Continuity and routing for agents working on Forest City (was GRIDLOCK '02), a single-program C++ open-world game with OpenStreetMap city packs.
---

# Forest City Knowledge Bundle

Lean agent navigation for this fork. The code in `gridlock.cpp`, `src/` and
`linux/`, the README, the city tools and Git history remain authoritative. This
bundle supplies continuity, provenance, and progressive discovery.

## Start here

- [Where work stands](handoff.md): read this first. Unfinished branches, next update, how a release is made.
- [Play tests by Astra](playtest-findings.md): faults with places, not all gone through.
- [Current project state](project-state.md) — fork lineage, branches, build
  state and verification limits.
- [Codebase map](codebase-map.md) — which file owns which system, in the
  program's section order.
- [Open questions](open-questions.md) — fork, licence and sharing matters
  waiting on an owner.
- [Storefronts checked against street photos](storefronts.md): which real
  shop fronts are confirmed, and how closely each matches, in percent.
- [Voice, calls and radios](voice.md): what must be decided before anybody builds
  them, cost and load. Nothing is built.
- [What looks and moves least like the real London](realism-list.md): ranked,
  with cause in the code, remedy and cost.
- [Remembered places](remembered-places.md): what stands for places Londoners
  remember, its sources, and what is a guess.
- [Sidewalks, paths, curbs and dead ends](streets.md): where they come from, the program
  that walks the whole city, baking single tiles.
- [Squirrel](squirrel.md) covers stunt detection, private clips, replay cameras and the daily contest.
- [Delaware Speedway](speedway.md): what is measured and what is guessed, what the
  wider map changes, races among friends as built, with numbers.
- [Menus](menus.md) covers the title and pause layouts, input and navigation.
- [VR and three screens](vr.md): how one moment becomes several pictures, comfort rules, what it costs, how to test
  without a headset, what still needs a real one.
- [Banks of creeks and rivers](banks.md): what is measured, how the pack stores slopes, traps.
- [Small tasks at local businesses](locals.md): what is played at each and how
  to turn one off when a business wants out.
- [How to write a story](stories.md): the table, the steps, how to test it.
- [High Water](tales/high-water.md), a story that is built: what in it is fact, and where
  that was read.
- Story plans, not built: `llm-wiki/tales/`, one file each, written for the kit of
  stories: [Second Shift](tales/second-shift.md),
  [Oak Street](tales/oak-street.md), [Lefts Only](tales/lefts-only.md).
- [Maintenance log](log.md) — newest-first material bundle changes.

Primary human and agent entry points are the
[README](https://github.com/MarcGodard/forestcity-519/blob/main/README.md) and
[agent router](https://github.com/MarcGodard/forestcity-519/blob/main/AGENTS.md).

This bundle follows the
[Open Knowledge Format v0.3 specification](https://github.com/open-knowledge-format/open-knowledge-format/blob/main/SPEC.md).
The code is under the MIT licence, city data and fonts keep their own; see
[open questions](open-questions.md), Q3.
