# CODEX.md

This project is intended to be worked on with Codex. Use this file as the Codex-specific companion to `AGENTS.md` and `LEARNINGS.md`.

## Required Reading

At the start of a Codex run:

1. Read `AGENTS.md`.
2. Read `LEARNINGS.md`.
3. Read `FEATURE_STATUS.md` if the task touches gameplay scope or asks what exists.
4. Read the relevant `docs/specs/*.md` file if implementing roadmap work.
5. Inspect the relevant code before changing it.

Do not rely on memory for architecture facts. This project has frame-timing, sprite ownership, palette, generated-asset, and state-machine constraints that need local confirmation.

## How Codex Should Work Here

Codex is expected to behave like a senior engineer on this repo:

- Be autonomous, but not reckless.
- Prefer implementation over speculation once the task is clear.
- Keep changes scoped to the request.
- Preserve user changes in the working tree.
- Build/test when code changes are made and the toolchain is available.
- Say exactly what was not verified when verification is blocked.
- Update docs when new durable architecture knowledge is discovered.

Documentation-only changes do not require a ROM build, but they should get a quick readback/sanity pass.

## Consulting Additional Codex Agents

If the Codex environment supports subagents or `codex exec`, use an additional Codex agent for significant review or design decisions.

Good times to consult another Codex agent:

- Before a large gameplay-system refactor.
- When choosing between competing data models.
- When touching scoring order, joker event semantics, or ownership/lifetime logic.
- When a change has a high risk of subtle GBA/UI timing regressions.
- Before finalizing a spec that will guide multiple future PRs.

If the user explicitly says to consult Codex, do not proceed with the implementation until the consulted Codex agent has responded or the user releases that requirement.

Suggested shell pattern when available:

```sh
codex exec "Please read AGENTS.md, LEARNINGS.md, and the relevant source/spec files. Review this plan for correctness, missing risks, and simpler alternatives. Write your response in markdown."
```

For larger prompts, write instructions to a temporary file and ask Codex to read it:

```sh
codex exec "Please read /tmp/instructions.md and write your review to /tmp/codex-review.md"
```

Then read the review file and incorporate or explicitly reject its recommendations.

## Review Standard

A useful Codex consultation should ask for:

- Correctness risks.
- Missed invariants.
- Simpler implementation paths.
- Test strategy.
- Compatibility with `AGENTS.md`, `LEARNINGS.md`, and relevant specs.

Do not use subagents as a substitute for reading the code yourself. Use them to catch blind spots.

## Codex Prompt Template

Use this template for larger internal reviews:

```md
Please review this Balatro-GBA task as a senior C/GBA engineer.

Required context:
- Read AGENTS.md.
- Read LEARNINGS.md.
- Read FEATURE_STATUS.md if feature scope matters.
- Read the relevant docs/specs file if this is roadmap work.
- Inspect the source files mentioned below.

Task:
<describe the requested change>

Current plan:
<describe proposed implementation>

Files likely involved:
<list files>

Please respond with:
- Blocking correctness issues.
- Architecture or invariant risks.
- Simpler alternatives.
- Test/build recommendations.
- Any spec/doc updates needed.
```

## What Not To Import From Other Projects

Do not add project rules that are specific to unrelated web/PWA repos, such as:

- Browser deployment workflows.
- Playwright production verification.
- Service worker rules.
- OAuth/OneDrive guidance.
- Claude-specific commands.
- Sandbox escape requirements.

This project's constraints are GBA/C/toolchain constraints, not web-app constraints.

