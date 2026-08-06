# ECR-15D2 EditorView0 rich-document projection

## Outcome

EditorView0 API 1 now owns a second, additive module for the reusable editor
document presentation boundary.  It consumes the bounded, source-authoritative
`EditorHeadlessUiFrame` supplied by Editor0 and publishes caller-owned rows,
spans, and markers.  No allocation, file policy, window, renderer, native
handle, callback, or re10 product concept crosses the boundary.

The projection is syntax-optional.  An active row can reveal exact Markdown
source while inactive rows publish rich semantic spans.  Every visible span
and marker retains exact source offsets, so a host can keep cursor placement,
selection, undo, Save, and accessibility reconciliation truthful.

## Shared presentation facts

- headings and heading levels;
- bold and italic emphasis;
- links, wiki links, media, inline code, tags, highlights, and revisions;
- bullet, ordered, task, quote-rail, and separator markers;
- source-revealed active rows and soft-wrap state;
- explicit caller capacities and truncation reporting.

The host still owns concrete font selection and measurement, glyph
rasterization, native accessibility adapters, clipboard and IME integration,
file dialogs, persistence, and product policy.

## Version and dependencies

- EditorView0 version: `0.2.0-dev`
- EditorView0 API: `1` (additive; no existing contract was removed or changed)
- Editor0: `80f585abf7cd326860a70432c48e99e8fc0d7977`, API 1
- UI0: `b1cf8e4fbe7e06b9799e251665bbe491ae4c22b5`, API 91
- ground0: `caac47239ef075369ded88e17fbffe78f35ba982`, Text Engine API 1,
  Presentation Engine API 1

## Producer evidence

- strict MSVC C11 `/W4 /WX` build: pass;
- dependency guard: pass;
- architecture and ownership audit: pass;
- EditorView0 producer suite: 95 checks, zero failures;
- deterministic chrome hash: `6de13eb872d1cbf9`;
- `git diff --check`: pass.

No native Linux or Android execution is claimed.
