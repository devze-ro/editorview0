static const EditorView0DocumentSpan *
document_span_kind(const EditorView0DocumentFrame *frame,
                   EditorView0DocumentSpanKind kind)
{
  for (UI0U32 index = 0; frame && index < frame->span_count; index += 1)
  {
    if (frame->spans[index].kind == kind) { return frame->spans + index; }
  }
  return 0;
}

static const EditorView0DocumentMarker *
document_marker_kind(const EditorView0DocumentFrame *frame,
                     EditorView0DocumentMarkerKind kind)
{
  for (UI0U32 index = 0; frame && index < frame->marker_count; index += 1)
  {
    if (frame->markers[index].kind == kind) { return frame->markers + index; }
  }
  return 0;
}

static UI0B32
document_row_is_exact_source(const EditorView0DocumentFrame *frame,
                             UI0U32 row_index)
{
  if (!frame || row_index >= frame->row_count) { return 0; }
  const EditorView0DocumentRow *row = frame->rows + row_index;
  if (!row->source_row || row->source_row->text.size == 0 ||
      row->span_count != 1 ||
      (row->flags & EditorView0DocumentRow_ActiveSource) == 0)
  {
    return 0;
  }
  const EditorView0DocumentSpan *span = frame->spans + row->first_span;
  return span->row_index == row_index &&
         span->kind == EditorView0DocumentSpan_Source &&
         span->text_start == 0 &&
         span->text_end == row->source_row->text.size &&
         span->source_start == row->source_row->source_start &&
         span->source_end == row->source_row->source_end;
}

static void
test_rich_document_projection(void)
{
  static const char *texts[] = {
    "# Premium writing",
    "A **bold** idea with _emphasis_, `code`, and [a link](https://example.test).",
    "- [x] Shared document semantics",
    "> Calm, focused composition",
    "A ==highlight==, ~~revision~~, #tag, and ![cover](cover.png).",
    "---",
    "Active **source** stays truthful",
  };
  EditorHeadlessUiRow source_rows[7];
  EditorHeadlessUiFrame source;
  EditorView0DocumentRow rows[32];
  EditorView0DocumentSpan spans[256];
  EditorView0DocumentMarker markers[32];
  EditorView0DocumentStorage storage = {rows, 32, spans, 256, markers, 32};
  EditorView0DocumentFrame frame;
  EditorView0DocumentBuildInput input = {0};
  UI0U64 source_at = 0;
  memset(source_rows, 0, sizeof(source_rows));
  memset(&source, 0, sizeof(source));
  for (UI0U32 index = 0; index < 7; index += 1)
  {
    UI0U64 size = (UI0U64)strlen(texts[index]);
    source_rows[index].text = str8((U8 *)texts[index], size);
    source_rows[index].source_start = source_at;
    source_rows[index].source_end = source_at + size;
    source_at += size + 1;
  }
  source.valid = 1;
  source.row_count = 7;
  source.rows = source_rows;
  source.cursor = source_rows[6].source_start + 8;
  input.source = &source;
  input.reveal_active_source = 1;

  CHECK(editorview0_document_storage_is_valid(&storage),
        "bounded rich-document storage is accepted");
  CHECK(editorview0_document_build(&input, &storage, &frame) && frame.valid,
        "rich-document projection builds from the Editor0 frame");
  CHECK(frame.row_count == 7 && !frame.truncated,
        "all bounded source rows project without truncation");
  CHECK(frame.rows[0].block_kind == EditorView0DocumentBlock_Heading &&
        frame.rows[0].heading_level == 1,
        "heading syntax projects to a semantic heading row");
  CHECK(document_span_kind(&frame, EditorView0DocumentSpan_Bold) != 0 &&
        document_span_kind(&frame, EditorView0DocumentSpan_Italic) != 0 &&
        document_span_kind(&frame, EditorView0DocumentSpan_InlineCode) != 0,
        "inline emphasis and code project without host Markdown parsing");
  CHECK(document_span_kind(&frame, EditorView0DocumentSpan_Link) != 0 &&
        document_span_kind(&frame, EditorView0DocumentSpan_Media) != 0,
        "links and media publish portable rich spans");
  CHECK(document_span_kind(&frame, EditorView0DocumentSpan_Highlight) != 0 &&
        document_span_kind(&frame, EditorView0DocumentSpan_Strikethrough) != 0 &&
        document_span_kind(&frame, EditorView0DocumentSpan_Tag) != 0,
        "highlight, revision, and tag semantics are reusable");
  CHECK(document_marker_kind(&frame, EditorView0DocumentMarker_TaskChecked) != 0 &&
        document_marker_kind(&frame, EditorView0DocumentMarker_QuoteRail) != 0 &&
        document_marker_kind(&frame, EditorView0DocumentMarker_Separator) != 0,
        "task, quote, and separator markers stay host-neutral");
  CHECK((frame.rows[6].flags & EditorView0DocumentRow_ActiveSource) != 0 &&
        frame.rows[6].span_count == 1 &&
        frame.spans[frame.rows[6].first_span].kind == EditorView0DocumentSpan_Source,
        "active row reveals exact Markdown source for truthful editing");
  CHECK(frame.spans[frame.rows[0].first_span].source_start ==
          source_rows[0].source_start + 2,
        "hidden heading syntax preserves exact source mapping");

  input.reveal_active_source = 0;
  CHECK(editorview0_document_build(&input, &storage, &frame) &&
        document_span_kind(&frame, EditorView0DocumentSpan_Bold) != 0,
        "syntax-optional projection can keep the active row rich");
  storage.span_capacity = EDITORVIEW0_DOCUMENT_MIN_SPANS - 1;
  CHECK(!editorview0_document_storage_is_valid(&storage) &&
        !editorview0_document_build(&input, &storage, &frame),
        "undersized document storage fails explicitly");
  CHECK(!editorview0_document_build(0, 0, 0),
        "invalid rich-document inputs are rejected");
}

static void
test_wrapped_active_source_projection(void)
{
  static const char *texts[] = {
    "Before",
    "Active **",
    "source** ",
    "wraps.",
    "After",
  };
  EditorHeadlessUiRow source_rows[5] = {0};
  EditorHeadlessUiFrame source = {0};
  EditorView0DocumentRow rows[32];
  EditorView0DocumentSpan spans[256];
  EditorView0DocumentMarker markers[32];
  EditorView0DocumentStorage storage = {rows, 32, spans, 256, markers, 32};
  EditorView0DocumentFrame frame = {0};
  EditorView0DocumentBuildInput input = {0};
  UI0U64 source_at = 0;

  source_rows[0].text = str8((U8 *)texts[0], (UI0U64)strlen(texts[0]));
  source_rows[0].source_start = source_at;
  source_rows[0].source_end = source_at + source_rows[0].text.size;
  source_rows[0].window_line = 40;
  source_at = source_rows[0].source_end + 1;
  for (UI0U32 index = 1; index <= 3; index += 1)
  {
    source_rows[index].text = str8((U8 *)texts[index],
                                   (UI0U64)strlen(texts[index]));
    source_rows[index].source_start = source_at;
    source_rows[index].source_end = source_at + source_rows[index].text.size;
    source_rows[index].window_line = 41;
    source_rows[index].visual_line_index = index - 1;
    if (index < 3)
    {
      source_rows[index].flags |= EditorHeadlessUiRowFlag_SoftWrapped;
    }
    source_at = source_rows[index].source_end;
  }
  source_at += 1;
  source_rows[4].text = str8((U8 *)texts[4], (UI0U64)strlen(texts[4]));
  source_rows[4].source_start = source_at;
  source_rows[4].source_end = source_at + source_rows[4].text.size;
  source_rows[4].window_line = 42;
  source.valid = 1;
  source.rows = source_rows;
  source.row_count = 5;
  source.cursor = source_rows[2].source_start;
  input.source = &source;
  input.reveal_active_source = 1;

  CHECK(editorview0_document_build(&input, &storage, &frame) && frame.valid,
        "wrapped cursor-derived active source builds");
  CHECK(document_row_is_exact_source(&frame, 1) &&
        document_row_is_exact_source(&frame, 2) &&
        document_row_is_exact_source(&frame, 3),
        "every consecutive visual wrap in the active logical line reveals exact source");
  CHECK((frame.rows[0].flags & EditorView0DocumentRow_ActiveSource) == 0 &&
        (frame.rows[4].flags & EditorView0DocumentRow_ActiveSource) == 0,
        "adjacent logical lines remain rich while the wrapped line is active");
  CHECK((frame.rows[1].flags & EditorView0DocumentRow_SoftWrapped) != 0 &&
        (frame.rows[2].flags & EditorView0DocumentRow_SoftWrapped) != 0 &&
        (frame.rows[3].flags & EditorView0DocumentRow_SoftWrapped) == 0,
        "projection preserves the producer soft-wrap sequence");

  for (UI0U32 cursor_row = 1; cursor_row <= 3; cursor_row += 1)
  {
    source.cursor = source_rows[cursor_row].source_start + 1;
    CHECK(editorview0_document_build(&input, &storage, &frame) &&
          document_row_is_exact_source(&frame, 1) &&
          document_row_is_exact_source(&frame, 2) &&
          document_row_is_exact_source(&frame, 3),
          "first, middle, and final visual-row cursors retain one active logical line");
  }

  source_rows[2].visual_line_index = 4;
  source.cursor = source_rows[2].source_start + 1;
  CHECK(editorview0_document_build(&input, &storage, &frame) &&
        (frame.rows[1].flags & EditorView0DocumentRow_ActiveSource) == 0 &&
        document_row_is_exact_source(&frame, 2) &&
        (frame.rows[3].flags & EditorView0DocumentRow_ActiveSource) == 0,
        "malformed nonconsecutive visual indices are not joined into one active group");
  source_rows[2].visual_line_index = 1;

  source.cursor = source_rows[3].source_end;
  CHECK(editorview0_document_build(&input, &storage, &frame) &&
        document_row_is_exact_source(&frame, 1) &&
        document_row_is_exact_source(&frame, 2) &&
        document_row_is_exact_source(&frame, 3) &&
        (frame.rows[4].flags & EditorView0DocumentRow_ActiveSource) == 0,
        "cursor at a logical-line end remains owned by the wrapped line across a newline gap");

  source_rows[4].source_start = source_rows[3].source_end;
  source_rows[4].source_end = source_rows[4].source_start + source_rows[4].text.size;
  source.cursor = source_rows[4].source_start;
  CHECK(editorview0_document_build(&input, &storage, &frame) &&
        (frame.rows[1].flags & EditorView0DocumentRow_ActiveSource) == 0 &&
        (frame.rows[2].flags & EditorView0DocumentRow_ActiveSource) == 0 &&
        (frame.rows[3].flags & EditorView0DocumentRow_ActiveSource) == 0 &&
        document_row_is_exact_source(&frame, 4),
        "shared source boundary keeps unique caret ownership in the following logical line");
}

static void
test_explicit_active_source_range(void)
{
  static const char *texts[] = {
    "Lead",
    "Paragraph ",
    "wrap one",
    "and a second hard line",
    "Tail",
  };
  EditorHeadlessUiRow source_rows[5] = {0};
  EditorHeadlessUiFrame source = {0};
  EditorView0DocumentRow rows[32];
  EditorView0DocumentSpan spans[256];
  EditorView0DocumentMarker markers[32];
  EditorView0DocumentStorage storage = {rows, 32, spans, 256, markers, 32};
  EditorView0DocumentFrame frame = {0};
  EditorView0DocumentBuildInput input = {0};
  UI0U64 source_at = 0;

  for (UI0U32 index = 0; index < 5; index += 1)
  {
    source_rows[index].text = str8((U8 *)texts[index],
                                   (UI0U64)strlen(texts[index]));
    source_rows[index].source_start = source_at;
    source_rows[index].source_end = source_at + source_rows[index].text.size;
    source_rows[index].window_line = 50 + index;
    source_at = source_rows[index].source_end + 1;
  }
  source_rows[2].source_start = source_rows[1].source_end;
  source_rows[2].source_end = source_rows[2].source_start + source_rows[2].text.size;
  source_rows[2].window_line = source_rows[1].window_line;
  source_rows[2].visual_line_index = 1;
  source_rows[1].flags |= EditorHeadlessUiRowFlag_SoftWrapped;
  source_rows[3].source_start = source_rows[2].source_end + 1;
  source_rows[3].source_end = source_rows[3].source_start + source_rows[3].text.size;
  source_rows[4].source_start = source_rows[3].source_end + 1;
  source_rows[4].source_end = source_rows[4].source_start + source_rows[4].text.size;
  source.valid = 1;
  source.rows = source_rows;
  source.row_count = 5;
  source.cursor = source_rows[4].source_start + 1;
  input.source = &source;
  input.reveal_active_source = 1;
  input.active_source_start = source_rows[1].source_start;
  input.active_source_end = source_rows[3].source_end;

  CHECK(editorview0_document_build(&input, &storage, &frame) && frame.valid,
        "explicit active source range builds independently of the cursor line");
  CHECK(document_row_is_exact_source(&frame, 1) &&
        document_row_is_exact_source(&frame, 2) &&
        document_row_is_exact_source(&frame, 3),
        "half-open active source range reveals every intersecting visual row");
  CHECK((frame.rows[0].flags & EditorView0DocumentRow_ActiveSource) == 0 &&
        (frame.rows[4].flags & EditorView0DocumentRow_ActiveSource) == 0,
        "half-open active range does not reveal rows outside either boundary");

  input.active_source_start = 0;
  input.active_source_end = source_rows[0].source_end;
  CHECK(editorview0_document_build(&input, &storage, &frame) &&
        document_row_is_exact_source(&frame, 0) &&
        (frame.rows[1].flags & EditorView0DocumentRow_ActiveSource) == 0,
        "explicit active range may begin at source byte zero");

  input.reveal_active_source = 0;
  CHECK(editorview0_document_build(&input, &storage, &frame) &&
        (frame.rows[0].flags & EditorView0DocumentRow_ActiveSource) == 0,
        "disabled source reveal ignores an otherwise valid explicit range");

  input.reveal_active_source = 1;
  input.active_source_start = 7;
  input.active_source_end = 7;
  CHECK(!editorview0_document_build(&input, &storage, &frame) && !frame.valid,
        "nonzero empty active source range is rejected rather than treated ambiguously");
  input.active_source_start = 9;
  input.active_source_end = 8;
  CHECK(!editorview0_document_build(&input, &storage, &frame) && !frame.valid,
        "reversed active source range is rejected");
}
