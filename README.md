# EditorView0

EditorView0 is the reusable presentation layer for the Editor0 rich-text
kernel. It composes one bounded editor window from:

- Editor0 document geometry and interaction semantics;
- UI0 layout, controls, focus, text fields, semantic tokens, and draw commands;
- caller-owned frame storage, text buffers, and host actions.

EditorView0 does not open windows, save files, own notes, choose a renderer, or
implement product policy. A product such as re10 renders the returned UI0 draw
commands, renders the Editor0 document frame inside `document_rect`, and applies
the returned actions through its existing session/lifecycle rules.

## Source consumption

Add these include roots:

- `editorview0/code`
- the exact pinned `editor0/code`
- the exact pinned `ui0/code`
- the exact pinned `ground0/code`

Include `editorview0.h`. Compile each dependency unity once and compile
`editorview0.c` exactly once. Do not compile the source listed in
`editorview0_manifest.txt` separately.

The public API is `EDITORVIEW0_API_VERSION 1`. Exact development pins are in
`vendor/*_dependency`.

## Frame contract

1. Initialize persistent `EditorView0State` once.
2. Provide caller-owned layout, signal, control, text-input, draw-command, and
   label arrays through `EditorView0Storage`.
3. Build the shared chrome with `editorview0_build_frame`.
4. Build Editor0 against `editorview0_document_viewport`.
5. Require `editorview0_document_frame_fits` before presenting the composed
   document.
6. Render UI0 commands and resolve their text through
   `editorview0_label_for_id`. Resolve exact shared control and text-field
   records through `editorview0_control_for_id` and
   `editorview0_text_input_for_id` when a native adapter needs authoritative
   bounds.
7. Apply action flags in the product host. Save, recovery, and lifecycle policy
   remain outside this package.

## Rich-document projection

`editorview0_document_build` preserves the Editor0 frame's exact visual rows
and source-byte identity while projecting reusable rich spans and markers. When
`reveal_active_source` is enabled, a zero/default `active_source_start` and
`active_source_end` pair derives the cursor-owned logical line and reveals
exact source on every consecutive soft-wrapped visual row in that line. A
caller that already owns a larger active-block decision may instead provide a
non-empty half-open `[active_source_start, active_source_end)` range. Every
visible row intersecting that neutral range reveals exact source; note, vault,
Markdown-block, and persistence policy remain outside EditorView0.

The input must be zero-initialized. A nonzero explicit range requires
`active_source_start < active_source_end`; reversed or nonzero empty ranges fail
instead of silently falling back to cursor behavior. Caret, selection,
hit-testing, shaping, and scroll visibility remain authoritative in the
supplied Editor0 frame.

The layout is responsive without hiding or clipping critical actions. Find/Replace accepts separate Replace and Replace All availability and a busy state so every host can prevent duplicate work without local widget policy. The responsive contract: a minimal
surface retains Save, Undo, Redo, More, and Find; medium and wide layouts expose
the complete formatting action set, while Find/Replace becomes two bounded
rows. Light, dark, and high-contrast appearances are resolved only
through UI0 semantic tokens.

## Adoption status

re10 is the first qualified production host for EditorView0 API 1. Its live
note-editor header, toolbar, Find/Replace surface, responsive composition, and
native-accessibility bounds come from the shared frame; product document,
persistence, recovery, lifecycle, rendering, and operating-system policy stay
in re10. See `docs/slices/ecr15e_re10_adoption_qualification.md` for the exact
evidence and non-claims.

## Validation

On Windows:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\check_dependencies.ps1
.\build\win32_build.bat
```

The strict build uses `/W4 /WX` and runs deterministic layout, interaction,
keyboard, text-input, appearance, capacity, and Editor0-composition checks.
The Linux entry point is provided for supported compile closure but native
Linux validation must not be claimed unless it is actually run on Linux.
