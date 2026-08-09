#include "editorview_document.h"

#include <string.h>

static UI0B32
editorview0_document_is_space(char value)
{
  return value == ' ' || value == '\t';
}

static UI0B32
editorview0_document_is_word(char value)
{
  return (value >= 'a' && value <= 'z') ||
         (value >= 'A' && value <= 'Z') ||
         (value >= '0' && value <= '9') || value == '-' || value == '_';
}

static UI0B32
editorview0_document_match(const char *text, UI0U64 size,
                           UI0U64 at, const char *needle, UI0U64 needle_size)
{
  return text && needle && at <= size && needle_size <= size - at &&
         memcmp(text + at, needle, (size_t)needle_size) == 0;
}

static UI0U64
editorview0_document_find(const char *text, UI0U64 size, UI0U64 at,
                          const char *needle, UI0U64 needle_size)
{
  if (!text || !needle || needle_size == 0 || at > size) { return size; }
  for (UI0U64 index = at; index + needle_size <= size; index += 1)
  {
    if (memcmp(text + index, needle, (size_t)needle_size) == 0) { return index; }
  }
  return size;
}

static UI0B32
editorview0_document_source_row_is_valid(const EditorHeadlessUiRow *row)
{
  return row && (row->text.str || row->text.size == 0) &&
         row->source_end >= row->source_start &&
         row->source_end - row->source_start >= row->text.size;
}

static UI0B32
editorview0_document_cursor_belongs_to_row(
  const EditorHeadlessUiFrame *source,
  UI0U32 row_index)
{
  if (!source || !source->rows || row_index >= source->row_count) { return 0; }
  const EditorHeadlessUiRow *row = source->rows + row_index;
  UI0B32 cursor_at_end_belongs_here =
    source->cursor == row->source_end &&
    (row_index + 1 == source->row_count ||
     source->rows[row_index + 1].source_start > source->cursor);
  return source->cursor >= row->source_start &&
         (source->cursor < row->source_end || cursor_at_end_belongs_here);
}

static UI0B32
editorview0_document_rows_share_logical_line(
  const EditorHeadlessUiRow *left,
  const EditorHeadlessUiRow *right)
{
  return left && right &&
         left->window_line == right->window_line &&
         left->source_end == right->source_start &&
         left->visual_line_index < ~(UI0U32)0 &&
         right->visual_line_index == left->visual_line_index + 1 &&
         (left->flags & EditorHeadlessUiRowFlag_SoftWrapped) != 0;
}

static UI0B32
editorview0_document_row_intersects_source_range(
  const EditorHeadlessUiRow *row,
  UI0U64 range_start,
  UI0U64 range_end)
{
  if (!row || range_end <= range_start) { return 0; }
  if (row->source_start == row->source_end)
  {
    return row->source_start >= range_start && row->source_start < range_end;
  }
  return row->source_start < range_end && row->source_end > range_start;
}

static UI0B32
editorview0_document_push_span(EditorView0DocumentFrame *frame,
                               const EditorView0DocumentStorage *storage,
                               UI0U32 row_index,
                               const EditorHeadlessUiRow *source_row,
                               UI0U64 text_start,
                               UI0U64 text_end,
                               EditorView0DocumentSpanKind kind,
                               EditorView0DocumentSpanFlags flags)
{
  if (!frame || !storage || !source_row || text_start >= text_end ||
      text_end > source_row->text.size)
  {
    return text_start == text_end;
  }
  if (frame->span_count >= storage->span_capacity)
  {
    frame->truncated = 1;
    return 0;
  }
  EditorView0DocumentSpan *span = storage->spans + frame->span_count++;
  *span = (EditorView0DocumentSpan){
    row_index,
    source_row->source_start + text_start,
    source_row->source_start + text_end,
    text_start,
    text_end,
    kind,
    flags,
  };
  return 1;
}

static UI0B32
editorview0_document_push_marker(EditorView0DocumentFrame *frame,
                                 const EditorView0DocumentStorage *storage,
                                 UI0U32 row_index,
                                 const EditorHeadlessUiRow *source_row,
                                 UI0U64 text_start,
                                 UI0U64 text_end,
                                 EditorView0DocumentMarkerKind kind,
                                 UI0U32 value)
{
  if (!frame || !storage || !source_row || text_start > text_end ||
      text_end > source_row->text.size)
  {
    return 0;
  }
  if (frame->marker_count >= storage->marker_capacity)
  {
    frame->truncated = 1;
    return 0;
  }
  EditorView0DocumentMarker *marker = storage->markers + frame->marker_count++;
  *marker = (EditorView0DocumentMarker){
    row_index,
    source_row->source_start + text_start,
    source_row->source_start + text_end,
    kind,
    value,
  };
  return 1;
}

static UI0B32
editorview0_document_push_inline(EditorView0DocumentFrame *frame,
                                 const EditorView0DocumentStorage *storage,
                                 UI0U32 row_index,
                                 const EditorHeadlessUiRow *row,
                                 UI0U64 start,
                                 UI0U64 end,
                                 EditorView0DocumentSpanKind plain_kind)
{
  const char *text = (const char *)row->text.str;
  UI0U64 plain_start = start;
  UI0U64 at = start;
  while (at < end)
  {
    UI0U64 open_size = 0;
    UI0U64 close_at = end;
    UI0U64 close_size = 0;
    UI0U64 content_start = at;
    UI0U64 content_end = at;
    EditorView0DocumentSpanKind kind = EditorView0DocumentSpan_Plain;
    EditorView0DocumentSpanFlags flags = EditorView0DocumentSpanFlag_None;
    UI0B32 matched = 0;

    if (editorview0_document_match(text, end, at, "![", 2))
    {
      UI0U64 label_end = editorview0_document_find(text, end, at + 2, "](", 2);
      UI0U64 target_end = label_end < end ?
        editorview0_document_find(text, end, label_end + 2, ")", 1) : end;
      if (label_end < end && target_end < end)
      {
        open_size = 2; close_at = label_end; close_size = target_end + 1 - label_end;
        content_start = at + open_size; content_end = label_end;
        kind = EditorView0DocumentSpan_Media;
        flags = EditorView0DocumentSpanFlag_Link;
        matched = 1;
      }
    }
    else if (editorview0_document_match(text, end, at, "![[", 3))
    {
      close_at = editorview0_document_find(text, end, at + 3, "]]", 2);
      if (close_at < end)
      {
        open_size = 3; close_size = 2; content_start = at + 3; content_end = close_at;
        kind = EditorView0DocumentSpan_Media;
        flags = EditorView0DocumentSpanFlag_Link;
        matched = 1;
      }
    }
    else if (editorview0_document_match(text, end, at, "[[", 2))
    {
      close_at = editorview0_document_find(text, end, at + 2, "]]", 2);
      if (close_at < end)
      {
        open_size = 2; close_size = 2; content_start = at + 2; content_end = close_at;
        kind = EditorView0DocumentSpan_Link;
        flags = EditorView0DocumentSpanFlag_Link;
        matched = 1;
      }
    }
    else if (text[at] == '[')
    {
      UI0U64 label_end = editorview0_document_find(text, end, at + 1, "](", 2);
      UI0U64 target_end = label_end < end ?
        editorview0_document_find(text, end, label_end + 2, ")", 1) : end;
      if (label_end < end && target_end < end)
      {
        open_size = 1; close_at = label_end; close_size = target_end + 1 - label_end;
        content_start = at + 1; content_end = label_end;
        kind = EditorView0DocumentSpan_Link;
        flags = EditorView0DocumentSpanFlag_Link;
        matched = 1;
      }
    }
    else if (editorview0_document_match(text, end, at, "**", 2) ||
             editorview0_document_match(text, end, at, "__", 2))
    {
      const char *delimiter = text + at;
      close_at = editorview0_document_find(text, end, at + 2, delimiter, 2);
      if (close_at < end)
      {
        open_size = close_size = 2; content_start = at + 2; content_end = close_at;
        kind = EditorView0DocumentSpan_Bold;
        flags = EditorView0DocumentSpanFlag_Emphasis;
        matched = 1;
      }
    }
    else if (editorview0_document_match(text, end, at, "~~", 2))
    {
      close_at = editorview0_document_find(text, end, at + 2, "~~", 2);
      if (close_at < end)
      {
        open_size = close_size = 2; content_start = at + 2; content_end = close_at;
        kind = EditorView0DocumentSpan_Strikethrough;
        flags = EditorView0DocumentSpanFlag_Strike;
        matched = 1;
      }
    }
    else if (editorview0_document_match(text, end, at, "==", 2))
    {
      close_at = editorview0_document_find(text, end, at + 2, "==", 2);
      if (close_at < end)
      {
        open_size = close_size = 2; content_start = at + 2; content_end = close_at;
        kind = EditorView0DocumentSpan_Highlight;
        flags = EditorView0DocumentSpanFlag_Background;
        matched = 1;
      }
    }
    else if (text[at] == '`')
    {
      close_at = editorview0_document_find(text, end, at + 1, "`", 1);
      if (close_at < end)
      {
        open_size = close_size = 1; content_start = at + 1; content_end = close_at;
        kind = EditorView0DocumentSpan_InlineCode;
        flags = EditorView0DocumentSpanFlag_Background |
                EditorView0DocumentSpanFlag_Monospace;
        matched = 1;
      }
    }
    else if ((text[at] == '*' || text[at] == '_') && at + 1 < end)
    {
      char delimiter[2] = {text[at], 0};
      close_at = editorview0_document_find(text, end, at + 1, delimiter, 1);
      if (close_at < end)
      {
        open_size = close_size = 1; content_start = at + 1; content_end = close_at;
        kind = EditorView0DocumentSpan_Italic;
        flags = EditorView0DocumentSpanFlag_Emphasis;
        matched = 1;
      }
    }
    else if (text[at] == '#' &&
             (at == start || editorview0_document_is_space(text[at - 1])) &&
             at + 1 < end && editorview0_document_is_word(text[at + 1]))
    {
      content_start = at;
      content_end = at + 1;
      while (content_end < end && editorview0_document_is_word(text[content_end]))
      {
        content_end += 1;
      }
      close_at = content_end;
      kind = EditorView0DocumentSpan_Tag;
      flags = EditorView0DocumentSpanFlag_Link;
      matched = 1;
    }

    if (!matched)
    {
      at += 1;
      continue;
    }
    if (kind == EditorView0DocumentSpan_Media &&
        !editorview0_document_push_marker(frame, storage, row_index, row,
          at, close_at + close_size, EditorView0DocumentMarker_Media, 0))
    {
      return 0;
    }
    if (!editorview0_document_push_span(frame, storage, row_index, row,
                                        plain_start, at, plain_kind,
                                        EditorView0DocumentSpanFlag_None) ||
        !editorview0_document_push_span(frame, storage, row_index, row,
                                        content_start, content_end, kind, flags))
    {
      return 0;
    }
    at = (open_size == 0 && close_size == 0) ? content_end : close_at + close_size;
    plain_start = at;
  }
  return editorview0_document_push_span(frame, storage, row_index, row,
                                        plain_start, end, plain_kind,
                                        EditorView0DocumentSpanFlag_None);
}

UI0B32
editorview0_document_storage_is_valid(const EditorView0DocumentStorage *storage)
{
  return storage && storage->rows &&
         storage->row_capacity >= EDITORVIEW0_DOCUMENT_MIN_ROWS &&
         storage->spans &&
         storage->span_capacity >= EDITORVIEW0_DOCUMENT_MIN_SPANS &&
         storage->markers &&
         storage->marker_capacity >= EDITORVIEW0_DOCUMENT_MIN_MARKERS;
}

UI0B32
editorview0_document_build(const EditorView0DocumentBuildInput *input,
                           const EditorView0DocumentStorage *storage,
                           EditorView0DocumentFrame *out_frame)
{
  if (out_frame) { *out_frame = (EditorView0DocumentFrame){0}; }
  if (!input || !input->source || !input->source->valid || !out_frame ||
      !editorview0_document_storage_is_valid(storage) ||
      (input->source->row_count && !input->source->rows))
  {
    return 0;
  }
  EditorView0DocumentFrame frame = {0};
  frame.rows = storage->rows;
  frame.spans = storage->spans;
  frame.markers = storage->markers;
  UI0B32 has_active_source_range =
    input->active_source_start != 0 || input->active_source_end != 0;
  if (has_active_source_range &&
      input->active_source_end <= input->active_source_start)
  {
    return 0;
  }
  UI0U32 source_count = input->source->row_count;
  if (source_count > storage->row_capacity)
  {
    source_count = storage->row_capacity;
    frame.truncated = 1;
  }
  for (UI0U32 row_index = 0; row_index < source_count; row_index += 1)
  {
    if (!editorview0_document_source_row_is_valid(
          input->source->rows + row_index))
    {
      return 0;
    }
  }

  UI0U32 active_first = source_count;
  UI0U32 active_one_past_last = source_count;
  if (input->reveal_active_source && !has_active_source_range)
  {
    for (UI0U32 row_index = 0; row_index < source_count; row_index += 1)
    {
      if (editorview0_document_cursor_belongs_to_row(input->source,
                                                      row_index))
      {
        active_first = row_index;
        active_one_past_last = row_index + 1;
        while (active_first > 0 &&
               editorview0_document_rows_share_logical_line(
                 input->source->rows + active_first - 1,
                 input->source->rows + active_first))
        {
          active_first -= 1;
        }
        while (active_one_past_last < source_count &&
               editorview0_document_rows_share_logical_line(
                 input->source->rows + active_one_past_last - 1,
                 input->source->rows + active_one_past_last))
        {
          active_one_past_last += 1;
        }
        break;
      }
    }
  }
  for (UI0U32 row_index = 0; row_index < source_count; row_index += 1)
  {
    const EditorHeadlessUiRow *source = input->source->rows + row_index;
    EditorView0DocumentRow *row = storage->rows + frame.row_count;
    *row = (EditorView0DocumentRow){0};
    row->source_row = source;
    row->first_span = frame.span_count;
    row->first_marker = frame.marker_count;
    row->block_kind = EditorView0DocumentBlock_Paragraph;
    if (source->flags & EditorHeadlessUiRowFlag_SoftWrapped)
    {
      row->flags |= EditorView0DocumentRow_SoftWrapped;
    }
    UI0B32 active = input->reveal_active_source &&
      (has_active_source_range ?
        editorview0_document_row_intersects_source_range(
          source, input->active_source_start, input->active_source_end) :
        (row_index >= active_first && row_index < active_one_past_last));
    UI0U64 start = 0;
    UI0U64 end = source->text.size;
    const char *text = (const char *)source->text.str;
    if (active)
    {
      row->flags |= EditorView0DocumentRow_ActiveSource;
      if (!editorview0_document_push_span(&frame, storage, frame.row_count,
                                          source, 0, end,
                                          EditorView0DocumentSpan_Source,
                                          EditorView0DocumentSpanFlag_Monospace))
      {
        return 0;
      }
    }
    else
    {
      while (start < end && editorview0_document_is_space(text[start])) { start += 1; }
      UI0U64 indent_end = start;
      if (start < end && text[start] == '#')
      {
        UI0U64 marker_end = start;
        while (marker_end < end && text[marker_end] == '#' &&
               marker_end - start < 6) { marker_end += 1; }
        if (marker_end < end && editorview0_document_is_space(text[marker_end]))
        {
          row->block_kind = EditorView0DocumentBlock_Heading;
          row->heading_level = (UI0U32)(marker_end - start);
          start = marker_end + 1;
          while (start < end && editorview0_document_is_space(text[start])) { start += 1; }
        }
      }
      else if (start < end && text[start] == '>')
      {
        UI0U64 marker_end = start + 1;
        if (marker_end < end && text[marker_end] == ' ') { marker_end += 1; }
        row->block_kind = EditorView0DocumentBlock_Quote;
        if (!editorview0_document_push_marker(&frame, storage, frame.row_count,
              source, start, marker_end, EditorView0DocumentMarker_QuoteRail, 0))
        {
          return 0;
        }
        start = marker_end;
      }
      else if (start + 1 < end &&
               (text[start] == '-' || text[start] == '*' || text[start] == '+') &&
               editorview0_document_is_space(text[start + 1]))
      {
        UI0U64 marker_end = start + 2;
        EditorView0DocumentMarkerKind marker_kind = EditorView0DocumentMarker_Bullet;
        if (marker_end + 3 < end && text[marker_end] == '[' &&
            text[marker_end + 2] == ']' &&
            editorview0_document_is_space(text[marker_end + 3]))
        {
          marker_kind = (text[marker_end + 1] == 'x' || text[marker_end + 1] == 'X') ?
            EditorView0DocumentMarker_TaskChecked : EditorView0DocumentMarker_TaskUnchecked;
          marker_end += 4;
        }
        row->block_kind = EditorView0DocumentBlock_ListItem;
        if (!editorview0_document_push_marker(&frame, storage, frame.row_count,
              source, start, marker_end, marker_kind, 0))
        {
          return 0;
        }
        start = marker_end;
      }
      else if (start < end && text[start] >= '0' && text[start] <= '9')
      {
        UI0U64 number_end = start;
        UI0U32 value = 0;
        while (number_end < end && text[number_end] >= '0' && text[number_end] <= '9')
        {
          if (value < 1000000u) { value = value * 10u + (UI0U32)(text[number_end] - '0'); }
          number_end += 1;
        }
        if (number_end + 1 < end &&
            (text[number_end] == '.' || text[number_end] == ')') &&
            editorview0_document_is_space(text[number_end + 1]))
        {
          row->block_kind = EditorView0DocumentBlock_ListItem;
          if (!editorview0_document_push_marker(&frame, storage, frame.row_count,
                source, start, number_end + 2,
                EditorView0DocumentMarker_Ordered, value))
          {
            return 0;
          }
          start = number_end + 2;
        }
      }
      if (row->block_kind == EditorView0DocumentBlock_Paragraph &&
          start + 2 < end &&
          ((text[start] == '-' && text[start + 1] == '-' && text[start + 2] == '-') ||
           (text[start] == '*' && text[start + 1] == '*' && text[start + 2] == '*')))
      {
        UI0B32 only_rule = 1;
        for (UI0U64 at = start + 3; at < end; at += 1)
        {
          if (!editorview0_document_is_space(text[at]) && text[at] != text[start])
          {
            only_rule = 0;
            break;
          }
        }
        if (only_rule)
        {
          row->block_kind = EditorView0DocumentBlock_Separator;
          if (!editorview0_document_push_marker(&frame, storage, frame.row_count,
                source, start, end, EditorView0DocumentMarker_Separator, 0))
          {
            return 0;
          }
          start = end;
        }
      }
      EditorView0DocumentSpanKind plain_kind =
        row->block_kind == EditorView0DocumentBlock_Heading ?
          EditorView0DocumentSpan_Heading : EditorView0DocumentSpan_Plain;
      if (indent_end && start < end &&
          !editorview0_document_push_span(&frame, storage, frame.row_count,
            source, 0, indent_end, EditorView0DocumentSpan_Plain,
            EditorView0DocumentSpanFlag_None))
      {
        return 0;
      }
      if (!editorview0_document_push_inline(&frame, storage, frame.row_count,
                                            source, start, end, plain_kind))
      {
        return 0;
      }
    }
    row->span_count = frame.span_count - row->first_span;
    row->marker_count = frame.marker_count - row->first_marker;
    frame.row_count += 1;
  }
  frame.valid = 1;
  *out_frame = frame;
  return 1;
}
