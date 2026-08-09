#ifndef EDITORVIEW_DOCUMENT_H
#define EDITORVIEW_DOCUMENT_H

#include "editor/editor_headless_ui.h"

enum
{
  EDITORVIEW0_DOCUMENT_MIN_ROWS = 32,
  EDITORVIEW0_DOCUMENT_MIN_SPANS = 256,
  EDITORVIEW0_DOCUMENT_MIN_MARKERS = 32,
};

typedef enum EditorView0DocumentBlockKind
{
  EditorView0DocumentBlock_Paragraph,
  EditorView0DocumentBlock_Heading,
  EditorView0DocumentBlock_ListItem,
  EditorView0DocumentBlock_Quote,
  EditorView0DocumentBlock_Code,
  EditorView0DocumentBlock_Separator,
} EditorView0DocumentBlockKind;

typedef enum EditorView0DocumentSpanKind
{
  EditorView0DocumentSpan_Plain,
  EditorView0DocumentSpan_Heading,
  EditorView0DocumentSpan_Bold,
  EditorView0DocumentSpan_Italic,
  EditorView0DocumentSpan_BoldItalic,
  EditorView0DocumentSpan_Link,
  EditorView0DocumentSpan_InlineCode,
  EditorView0DocumentSpan_Strikethrough,
  EditorView0DocumentSpan_Highlight,
  EditorView0DocumentSpan_Tag,
  EditorView0DocumentSpan_Code,
  EditorView0DocumentSpan_Source,
  EditorView0DocumentSpan_Media,
} EditorView0DocumentSpanKind;

typedef enum EditorView0DocumentMarkerKind
{
  EditorView0DocumentMarker_Bullet,
  EditorView0DocumentMarker_Ordered,
  EditorView0DocumentMarker_TaskUnchecked,
  EditorView0DocumentMarker_TaskChecked,
  EditorView0DocumentMarker_QuoteRail,
  EditorView0DocumentMarker_Separator,
  EditorView0DocumentMarker_Media,
} EditorView0DocumentMarkerKind;

typedef UI0U32 EditorView0DocumentRowFlags;
enum
{
  EditorView0DocumentRow_None = 0,
  EditorView0DocumentRow_ActiveSource = (1u << 0),
  EditorView0DocumentRow_SoftWrapped = (1u << 1),
};

typedef UI0U32 EditorView0DocumentSpanFlags;
enum
{
  EditorView0DocumentSpanFlag_None = 0,
  EditorView0DocumentSpanFlag_Emphasis = (1u << 0),
  EditorView0DocumentSpanFlag_Link = (1u << 1),
  EditorView0DocumentSpanFlag_Background = (1u << 2),
  EditorView0DocumentSpanFlag_Strike = (1u << 3),
  EditorView0DocumentSpanFlag_Monospace = (1u << 4),
};

typedef struct EditorView0DocumentSpan
{
  UI0U32 row_index;
  UI0U64 source_start;
  UI0U64 source_end;
  UI0U64 text_start;
  UI0U64 text_end;
  EditorView0DocumentSpanKind kind;
  EditorView0DocumentSpanFlags flags;
} EditorView0DocumentSpan;

typedef struct EditorView0DocumentMarker
{
  UI0U32 row_index;
  UI0U64 source_start;
  UI0U64 source_end;
  EditorView0DocumentMarkerKind kind;
  UI0U32 value;
} EditorView0DocumentMarker;

typedef struct EditorView0DocumentRow
{
  const EditorHeadlessUiRow *source_row;
  UI0U32 first_span;
  UI0U32 span_count;
  UI0U32 first_marker;
  UI0U32 marker_count;
  EditorView0DocumentBlockKind block_kind;
  EditorView0DocumentRowFlags flags;
  UI0U32 heading_level;
} EditorView0DocumentRow;

typedef struct EditorView0DocumentStorage
{
  EditorView0DocumentRow *rows;
  UI0U32 row_capacity;
  EditorView0DocumentSpan *spans;
  UI0U32 span_capacity;
  EditorView0DocumentMarker *markers;
  UI0U32 marker_capacity;
} EditorView0DocumentStorage;

typedef struct EditorView0DocumentBuildInput
{
  const EditorHeadlessUiFrame *source;
  UI0B32 reveal_active_source;
  /*
   * Optional caller-owned half-open source range.  The zero/default pair
   * keeps cursor-derived active-logical-line behavior.
   */
  UI0U64 active_source_start;
  UI0U64 active_source_end;
} EditorView0DocumentBuildInput;

typedef struct EditorView0DocumentFrame
{
  UI0B32 valid;
  UI0B32 truncated;
  UI0U32 row_count;
  UI0U32 span_count;
  UI0U32 marker_count;
  EditorView0DocumentRow *rows;
  EditorView0DocumentSpan *spans;
  EditorView0DocumentMarker *markers;
} EditorView0DocumentFrame;

UI0B32 editorview0_document_storage_is_valid(
  const EditorView0DocumentStorage *storage);
UI0B32 editorview0_document_build(
  const EditorView0DocumentBuildInput *input,
  const EditorView0DocumentStorage *storage,
  EditorView0DocumentFrame *out_frame);

#endif /* EDITORVIEW_DOCUMENT_H */
