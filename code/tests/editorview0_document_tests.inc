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
  EditorView0DocumentBuildInput input;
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
