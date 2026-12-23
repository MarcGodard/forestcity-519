---
type: Open Questions
title: GRIDLOCK '02 Open Questions
description: Unresolved fork, licence and sharing matters that affect how work in this copy is shared.
tags: [gridlock, fork, questions]
status: draft
generated:
  by: anthropic/claude-opus-5-5
  at: "2026-12-22T22:00:00-05:00"
sources:
  - id: origin
    resource: https://github.com/MarcGodard/gridlock-02
    title: origin repository (MarcGodard)
  - id: upstream
    resource: https://github.com/OminousIndustries/gridlock-02
    title: upstream repository (original publication)
---

# Open Questions

## Q1. How this copy shares work with origin

- **Open:** does work here go straight to `origin` (MarcGodard/gridlock-02),
  to a separate fork under the user's account by pull request, or stay local?
- **Why it matters:** it decides whether commits here should be shaped for
  Marc's review and whether a new remote is needed.
- **Known:** local Git user is the user, while all 54 fork commits are Marc's;
  `origin` points at Marc's repository.
- **Who resolves:** the user, with Marc where origin is concerned.
- **Until then:** commit only when asked; never push.

## Q2. Whether origin wants the agent context

- **Open:** `AGENTS.md`, `llm-wiki/`, `scripts/check_repo_context.py` and the
  `make check` target are new to this fork. Should they go to origin, or stay
  on a local branch?
- **Why it matters:** adding them to origin changes a shared repository; they
  are new files apart from three lines in `Makefile`, so they will not conflict
  with game work.
- **Who resolves:** the user, and Marc for origin.

## Q3. No licence

- **Open:** neither upstream nor origin has a licence file, and the README
  names none for the code. Only the Linux fonts (SIL OFL, Apache 2.0) and the
  OpenStreetMap data (ODbL) state their terms.
- **Why it matters:** without a licence, reuse and redistribution rights in
  the code are unclear; this bundle declares no `license` for that reason.
- **Who resolves:** the original author (upstream), then Marc.
- **Until then:** do not add a licence or licence claims.
