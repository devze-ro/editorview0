# AGENTS.md - EditorView0 reusable editor presentation

EditorView0 is a source-consumed native editor-presentation package. Preserve
explicit caller-owned storage, deterministic frame records, bounded visible
work, and exact Editor0/UI0/Ground0 dependency closure.

## Ownership

- EditorView0 owns reusable editor composition: document viewport geometry,
  title/status chrome, formatting toolbar, Find/Replace presentation, generic
  input routing, and host-neutral accessibility records.
- UI0 is the sole implementation path for generic panels, labels, buttons,
  text inputs, focus, state styling, layout, and generic draw commands.
- Editor0 owns source-authoritative document, interaction, semantic actions,
  source mapping, and headless document-frame production.
- Hosts own persistence, Save/recovery/autosave policy, notes/vaults, product
  commands, fonts/rasterization, native accessibility adapters, windows, and
  platform integration.
- Do not add re10, Reader, EPUB, database, note, vault, or recovery policy.

## Architecture

- Include `code/editorview0.h`; compile `code/editorview0.c` exactly once.
- Do not copy Editor0 or UI0 implementation sources into this repository.
- Pin exact clean Editor0 and UI0 commits and their API/version metadata.
- Keep all per-frame arrays caller-owned. No hidden heap, threads, locks,
  mutable process-global policy, vtables, callback frameworks, or event buses.
- Visible work is bounded by the UI record caps and the supplied Editor0 frame,
  never total document size.
- Source coordinates remain unsigned 64-bit half-open ranges.

## UI rules

- Use UI0 semantic tokens for colors, spacing, radii, typography, density, and
  state variants. Do not hard-code product colors.
- Hover, active, selected, disabled, and keyboard-focus-visible states must be
  distinct in light, dark, and high-contrast-qualified themes.
- Standard editing must be immediately legible; Vim is host/editor policy, not
  the assumed presentation mode.
- Narrow layouts must remain usable without clipped critical actions.
- Do not claim visual quality without inspecting rendered captures.

## Verification

Run exact dependency guards, the source/ownership audit, strict C11 warning-as-
error package build, deterministic light/dark/narrow/interaction tests, capacity
and invalid-input tests, document-frame projection tests, and resource teardown.
Native Linux or Android may be claimed only when actually run.

Every meaningful change updates architecture/provenance/slice docs and records
exact API/version effects, verification evidence, skips, and remaining risk.
Publication and promotion require separate authorization.
