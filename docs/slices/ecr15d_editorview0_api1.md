# ECR-15D — EditorView0 API 1

Date: 2026-08-06

## Outcome

This slice establishes the first reusable editor presentation package. It is a
new source-consumed repository, not a re10-local widget copy. EditorView0 binds
Editor0 API 1 to UI0 API 91 while keeping product and operating-system policy in
the host.

The package exposes:

- responsive wide and compact editor composition;
- light, dark, and explicit high-contrast semantic appearances;
- UI0-owned Save, Undo, Redo, complete production formatting, Find, and Replace controls;
- UI0-owned focus traversal and editable Find/Replace text fields;
- caller-owned storage and text buffers;
- stable action flags rather than product callbacks or global policy;
- stable label, control-record, and text-input-record lookup for rendering and
  native accessibility without local widget geometry;
- separate neutral Replace/Replace All availability and Find busy-state projection;
- an exact Editor0 document viewport and a composition-fit validator.

## Ownership closure

- Editor0 still owns document text, selection, caret, undo, shaping, and bounded
  headless document geometry.
- UI0 still owns generic layout, signals/focus, controls, text input, semantic
  tokens, and draw commands.
- EditorView0 owns only their reusable editor composition.
- A host still owns native windows/rendering, persistence, Save, recovery,
  lifecycle, note/vault policy, and user-visible product status.

There are no copied dependency sources. The manifest contains one owned source
module. No Reader, database, vault, recovery, Win32, or Android policy was added.

## Exact dependencies

- Editor0 `80f585abf7cd326860a70432c48e99e8fc0d7977`, API 1,
  version `0.1.0-dev`.
- UI0 `b1cf8e4fbe7e06b9799e251665bbe491ae4c22b5`, API 91,
  version `0.1.0-dev`.
- ground0 `caac47239ef075369ded88e17fbffe78f35ba982`, Text Engine API 1,
  Presentation Engine API 1, version `0.4.4-dev`.

No dependency API or version was changed by this slice.

## Validation evidence

- PowerShell exact dependency/API/version guard: passed.
- Architecture and ownership audit: passed.
- Strict MSVC C11 `/W4 /WX` build: passed.
- Headless API acceptance: 82 checks, zero failures.
- Deterministic layout/control/draw aggregate:
  `6de13eb872d1cbf9`.
- Wide/compact layout, light/dark/high contrast, pointer/keyboard parity,
  disabled state, Find editing/commit, label lookup, insufficient storage,
  invalid viewport/buffer, exact Editor0 viewport, and out-of-bounds document
  refusal: passed.
- Compact-width label sizing and the minimal/complete-toolbar breakpoints were
  corrected after inspection of real re10 captures; the shared frame now
  removes secondary controls before toolbar labels can clip, and compact
  Find/Replace actions retain their complete labels.
- `git diff --check`: passed.

## Explicit non-claims

This API slice does not claim final visual polish or production release. Visual
captures have not yet been inspected, re10 has not yet adopted EditorView0, and
the standalone premium proof host remains a later ECR-15 slice. Native Linux and
Android validation were not run on this Windows machine.
