# ECR-16A EditorView0 wrapped active-source projection

Date: 2026-08-09

Status: implementation `b5c9cf958fee11762de1984380862a09e9a31474`
and exact Editor0 hardening-pin refresh
`ddc6472c6f1756a89db54393b7477291422a9fec` are published on
`codex/ecr16a-wrapped-source-projection` and are ancestors of canonical
`main`.

## Outcome

EditorView0 API 1 now projects one cursor-owned logical source line as a single
active editing context across all of its consecutive Editor0 visual wraps.
Moving the caret across a wrap boundary no longer changes only one fragment
between exact source and rich presentation. Every active visual row remains a
borrow of the source-authoritative Editor0 frame and emits an exact half-open
`EditorView0DocumentSpan_Source` range.

Callers that already own a larger active-block decision may provide a neutral
optional `[active_source_start, active_source_end)` range. Visible rows that
intersect that range reveal exact source even when the cursor is elsewhere.
The zero/default range pair preserves cursor-derived behavior. A nonzero empty
or reversed range is invalid and fails explicitly.

## Ownership and bounds

- Editor0 continues to own wrapping, shaping, caret and selection geometry,
  hit testing, viewport visibility, interaction, and source mapping.
- EditorView0 owns only active-source presentation grouping and the projected
  rich row/span/marker records.
- UI0 remains the sole generic chrome, layout, focus, control, and semantic
  token path. No UI0 change is required by this slice.
- Hosts continue to own native rendering, accessibility adapters, persistence,
  notes/vaults, and product Markdown-block policy.
- The grouping pass is bounded by the supplied visible Editor0 frame and the
  caller-owned EditorView0 row capacity. It adds no allocation, thread, lock,
  callback, provider table, or mutable global state.

Cursor fallback first chooses exactly one visual row with the same half-open
boundary rule used by the existing projection. It then expands only through
contiguous rows with the same `window_line`, consecutive `visual_line_index`
values, exact source-boundary continuity, and an upstream soft-wrap flag. This
prevents unrelated or malformed rows from being joined solely because they
share a line number.

## API and version effects

- EditorView0 version: `0.3.0-dev`
- EditorView0 API: `1`
- `EditorView0DocumentBuildInput` adds optional unsigned 64-bit
  `active_source_start` and `active_source_end` fields.
- Editor0 is pinned exactly to coordinated ECR-16A producer
  `12935bd70ee0cb8a721c66a66bceba6f5df1d964`, API 1, version
  `0.2.0-dev`.
- UI0 remains API 91 and ground0 Text/Presentation APIs remain 1/1.

The new fields are additive for source consumers. Build inputs must be
zero-initialized so the default pair selects cursor-derived behavior.

## Producer acceptance

The package suite covers:

- cursor ownership in the first, middle, final, and exact-boundary positions of
  a wrapped logical line;
- exact Source spans on every consecutive active visual row;
- rich adjacent logical lines and preserved soft-wrap flags;
- unique following-line ownership at a shared source boundary;
- explicit active ranges spanning wrapped and hard source lines;
- a half-open explicit range beginning at source byte zero;
- disabled reveal, nonzero empty range, reversed range, invalid input, and
  insufficient caller storage.

Current local producer evidence:

- exact Editor0/UI0/ground0 dependency guard: passed;
- architecture and ownership audit: passed;
- strict MSVC C11 `/W4 /WX` build: passed;
- EditorView0 API-1 producer suite: 112 checks, zero failures;
- deterministic chrome aggregate: `6de13eb872d1cbf9`;
- `git diff --check`: passed.

Native Linux and Android execution remain unclaimed on this Windows machine.

The exact Editor0 pin was refreshed after the producer's API-1-compatible
standard-selection placement hardening. EditorView0 source and behavior are
unchanged: the new producer commit preserves API 1 and version `0.2.0-dev`.
The dependency guard, architecture audit, strict build, and complete 112-check
producer suite were rerun against that exact commit with zero failures.

## Remaining risk

This producer slice does not itself make a caret on a later-than-viewport wrap
visible or turn logical Up/Down motion into visual-row motion; those remain in
the coordinated Editor0 producer and host adoption. It also does not claim a
CommonMark paragraph across multiple hard lines unless the caller supplies the
explicit active source range. Inactive rich projection still uses the supplied
Editor0 row geometry; a future collapsed display-stop contract would be needed
before claiming identical geometry for every hidden delimiter and target.
