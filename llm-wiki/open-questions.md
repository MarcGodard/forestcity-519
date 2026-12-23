---
type: Open Questions
title: Forest City Open Questions
description: Unresolved fork, licence and sharing matters that affect how work in this copy is shared.
tags: [gridlock, fork, questions]
status: draft
generated:
  by: anthropic/claude-opus-5-6
  at: "2026-12-22T22:20:00-05:00"
sources:
  - id: origin
    resource: https://github.com/MarcGodard/forestcity-519
    title: origin repository (MarcGodard)
  - id: upstream
    resource: https://github.com/OminousIndustries/gridlock-02
    title: upstream repository (original publication)
---

# Open Questions

## Q1. How this copy shares work with origin

- **Open:** should further work here, starting with the London bus, go straight
  to `origin` (MarcGodard/forestcity-519), through a pull request, or stay local?
- **Why it matters:** it decides whether commits here should be shaped for
  Marc's review and whether a new remote is needed.
- **Known:** the agent context commit `e5102ec` is on `origin/main`, merged by
  Marc in `8800834`. How later work should travel has not been stated.
- **Who resolves:** the user, with Marc where origin is concerned.
- **Until then:** commit only when asked; never push unasked.

## Q2. Whether origin wants the agent context (answered 2026-12-22)

- **Answer:** yes. Marc merged it into `origin/main` (`8800834`) and has since
  updated the codebase map there (`3c5cb9d`).

## Q3. Licence (answered 2026-12-23)

- **Answer:** upstream is in the public domain since its commit `844c4c4`
  (Unlicense). This fork's own code is MIT, © Marc Godard and Jon Kostyniuk,
  see `LICENSE` and the README's Licence section.
- **Not covered:** city packs (OpenStreetMap data, ODbL) and `linux/fonts`
  (SIL OFL, Apache 2.0) keep their own terms.
