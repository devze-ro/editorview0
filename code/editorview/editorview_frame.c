#include "editorview_frame.h"

#include <string.h>

typedef struct EditorView0LayoutIds
{
  UI0S32 root;
  UI0S32 header;
  UI0S32 title;
  UI0S32 subtitle;
  UI0S32 dirty;
  UI0S32 toolbar;
  UI0S32 save;
  UI0S32 undo;
  UI0S32 redo;
  UI0S32 bold;
  UI0S32 italic;
  UI0S32 link;
  UI0S32 media;
  UI0S32 inline_code;
  UI0S32 inline_menu;
  UI0S32 block_menu;
  UI0S32 table_menu;
  UI0S32 heading;
  UI0S32 mode;
  UI0S32 open_find;
  UI0S32 find;
  UI0S32 find_search_row;
  UI0S32 find_replace_row;
  UI0S32 find_input;
  UI0S32 find_previous;
  UI0S32 find_next;
  UI0S32 replace_input;
  UI0S32 replace_one;
  UI0S32 replace_all;
  UI0S32 close_find;
  UI0S32 document;
  UI0S32 status;
  UI0S32 status_text;
  UI0S32 status_mode;
} EditorView0LayoutIds;

static const char *
editorview0_text_or(const char *text, const char *fallback)
{
  return text ? text : fallback;
}

static UI0S32
editorview0_text_length(const char *text)
{
  size_t length = text ? strlen(text) : 0;
  return length > 0x7fffffffu ? 0x7fffffff : (UI0S32)length;
}

static UI0S32
editorview0_add_box(UI0LayoutContext *layout,
                    const char *name,
                    UI0S32 parent,
                    UI0Axis axis,
                    UI0SizeRule width,
                    UI0SizeRule height,
                    UI0Insets padding,
                    UI0S32 gap,
                    UI0BoxFlags flags)
{
  UI0BoxDesc desc = ui0_box_desc(name, parent, axis, width, height);
  desc.padding = padding;
  desc.gap = gap;
  desc.flags = flags;
  return ui0_layout_add_box(layout, &desc);
}

static UI0ControlSpec
editorview0_control_spec(const char *name,
                         UI0S32 box,
                         const char *label,
                         UI0ControlFlags flags)
{
  UI0ControlSpec spec;
  memset(&spec, 0, sizeof(spec));
  spec.id = ui0_id_from_string(name);
  spec.box_index = box;
  spec.root = UI0RootKind_Normal;
  spec.label = label;
  spec.flags = flags;
  return spec;
}

static UI0B32
editorview0_push_label(EditorView0Frame *frame,
                       const EditorView0Storage *storage,
                       UI0ID id,
                       const char *text,
                       UI0S32 text_length)
{
  EditorView0LabelRecord *record;
  if (!frame || !storage || !storage->label_records ||
      frame->label_count >= storage->label_record_capacity)
  {
    if (frame)
    {
      frame->error_flags |= EditorView0Error_Capacity;
    }
    return 0;
  }
  record = &storage->label_records[frame->label_count++];
  record->id = id;
  record->text = text ? text : "";
  record->text_length = text_length >= 0 ? text_length : editorview0_text_length(text);
  return 1;
}

static UI0ControlResult
editorview0_label(EditorView0Frame *frame,
                  const EditorView0Storage *storage,
                  const char *name,
                  UI0S32 box,
                  const char *label)
{
  UI0ControlSpec spec = editorview0_control_spec(name, box, label, UI0Control_None);
  editorview0_push_label(frame, storage, spec.id, label, -1);
  return ui0_label(&frame->controls, &frame->layout, spec);
}

static UI0ControlResult
editorview0_button(EditorView0State *state,
                   EditorView0Frame *frame,
                   const EditorView0Storage *storage,
                   const char *name,
                   UI0S32 box,
                   const char *label,
                   UI0ControlFlags flags)
{
  UI0ControlSpec spec = editorview0_control_spec(name, box, label, flags);
  editorview0_push_label(frame, storage, spec.id, label, -1);
  return ui0_text_button(&frame->controls,
                         &state->signals,
                         &frame->layout,
                         spec);
}

static void
editorview0_take_action(EditorView0Frame *frame,
                        UI0ControlResult result,
                        EditorView0ActionFlags action)
{
  if (result.clicked)
  {
    frame->actions |= action;
  }
}

static UI0ResolvedTheme
editorview0_resolve_theme(EditorView0Appearance appearance)
{
  UI0ThemeKind kind = appearance == EditorView0Appearance_Light
                        ? UI0ThemeKind_Light
                        : UI0ThemeKind_Dark;
  UI0TokenSet defaults = ui0_default_tokens(kind);
  UI0ResolvedTheme base = ui0_resolve_tokens(&defaults);
  UI0TokenPatch patch = ui0_token_patch(kind);

  ui0_token_patch_set_spacing(&patch, UI0SpacingRole_PageMargin, 12);
  ui0_token_patch_set_spacing(&patch, UI0SpacingRole_SectionGap, 8);
  ui0_token_patch_set_spacing(&patch, UI0SpacingRole_ToolbarGap, 4);
  ui0_token_patch_set_spacing(&patch, UI0SpacingRole_ControlGap, 4);
  ui0_token_patch_set_radius(&patch, UI0RadiusRole_Panel, 12);
  ui0_token_patch_set_radius(&patch, UI0RadiusRole_Control, 8);
  ui0_token_patch_set_radius(&patch, UI0RadiusRole_Input, 8);

  if (appearance == EditorView0Appearance_HighContrast)
  {
    UI0Color black = UI0_COLOR_RGB(0, 0, 0);
    UI0Color white = UI0_COLOR_RGB(255, 255, 255);
    UI0Color yellow = UI0_COLOR_RGB(255, 226, 0);
    UI0Color cyan = UI0_COLOR_RGB(0, 229, 255);
    UI0Color red = UI0_COLOR_RGB(255, 72, 72);
    UI0Color green = UI0_COLOR_RGB(74, 255, 128);
    ui0_token_patch_set_color(&patch, UI0ColorRole_AppBackground, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_SidebarBackground, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Surface, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_SurfaceElevated, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_SurfaceMuted, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Border, white);
    ui0_token_patch_set_color(&patch, UI0ColorRole_BorderMuted, white);
    ui0_token_patch_set_color(&patch, UI0ColorRole_TextPrimary, white);
    ui0_token_patch_set_color(&patch, UI0ColorRole_TextSecondary, white);
    ui0_token_patch_set_color(&patch, UI0ColorRole_TextMuted, white);
    ui0_token_patch_set_color(&patch, UI0ColorRole_TextOnFill, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Accent, yellow);
    ui0_token_patch_set_color(&patch, UI0ColorRole_AccentHover, yellow);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Success, green);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Warning, yellow);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Danger, red);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Selection, cyan);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Badge, yellow);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Button, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Input, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Focus, yellow);
    ui0_token_patch_set_color(&patch, UI0ColorRole_Overlay, black);
    ui0_token_patch_set_color(&patch, UI0ColorRole_ControlPrimary, yellow);
    ui0_token_patch_set_color(&patch, UI0ColorRole_ControlPrimaryHover, white);
    ui0_token_patch_set_color(&patch, UI0ColorRole_ControlPrimaryActive, cyan);
    ui0_token_patch_set_color(&patch, UI0ColorRole_TextOnPrimary, black);
  }

  return ui0_resolve_token_patch(&base, &patch);
}

static UI0B32
editorview0_build_layout(const EditorView0FrameInput *input,
                         EditorView0Frame *frame,
                         EditorView0LayoutIds *ids)
{
  UI0S32 margin = ui0_theme_spacing(&frame->resolved_theme, UI0SpacingRole_PageMargin);
  UI0S32 section_gap = ui0_theme_spacing(&frame->resolved_theme, UI0SpacingRole_SectionGap);
  UI0S32 control_gap = ui0_theme_spacing(&frame->resolved_theme, UI0SpacingRole_ControlGap);
  UI0Insets none = ui0_insets_all(0);
  UI0Insets root_padding = ui0_insets_all(margin);
  UI0Insets horizontal_padding = ui0_insets_xy(8, 5);
  UI0SizeRule fill_width = ui0_size_fill(1, 0, UI0LayoutNoMax);
  UI0SizeRule fill_height = ui0_size_fill(1, 120, UI0LayoutNoMax);
  UI0SizeRule fixed_full_width = ui0_size_fill(1, 0, UI0LayoutNoMax);
  UI0S32 button_h = 32;
  UI0S32 toolbar_height = 42;
  UI0S32 find_height = frame->compact ? 88 : 46;

  memset(ids, 0xff, sizeof(*ids));
  ids->root = editorview0_add_box(&frame->layout, "editorview.root",
                                  UI0LayoutInvalidIndex, UI0Axis_Y,
                                  ui0_size_fixed(input->viewport.w),
                                  ui0_size_fixed(input->viewport.h),
                                  root_padding, section_gap, UI0BoxFlag_Clip);
  ids->header = editorview0_add_box(&frame->layout, "editorview.header",
                                    ids->root, UI0Axis_X,
                                    fixed_full_width, ui0_size_fixed(56),
                                    horizontal_padding, 8, UI0BoxFlag_Clip);
  ids->title = editorview0_add_box(&frame->layout, "editorview.header.title",
                                   ids->header, UI0Axis_X,
                                   ui0_size_fill(3, 80, UI0LayoutNoMax),
                                   ui0_size_fixed(40), none, 0, UI0BoxFlag_Clip);
  ids->subtitle = editorview0_add_box(&frame->layout, "editorview.header.subtitle",
                                      ids->header, UI0Axis_X,
                                      ui0_size_fill(2, 60, UI0LayoutNoMax),
                                      ui0_size_fixed(40), none, 0, UI0BoxFlag_Clip);
  ids->dirty = editorview0_add_box(&frame->layout, "editorview.header.dirty",
                                   ids->header, UI0Axis_X,
                                   ui0_size_fixed(input->dirty ? 88 : 0),
                                   ui0_size_fixed(40), none, 0, UI0BoxFlag_Clip);

  ids->toolbar = editorview0_add_box(&frame->layout, "editorview.toolbar",
                                     ids->root, UI0Axis_X,
                                     fixed_full_width, ui0_size_fixed(toolbar_height),
                                     ui0_insets_xy(3, 5), control_gap, UI0BoxFlag_Clip);
  ids->save = editorview0_add_box(&frame->layout, "editorview.toolbar.save", ids->toolbar,
                                  UI0Axis_X, ui0_size_fixed(frame->compact ? 52 : 64),
                                  ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  ids->undo = editorview0_add_box(&frame->layout, "editorview.toolbar.undo", ids->toolbar,
                                  UI0Axis_X, ui0_size_fixed(frame->compact ? 48 : 64),
                                  ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  ids->redo = editorview0_add_box(&frame->layout, "editorview.toolbar.redo", ids->toolbar,
                                  UI0Axis_X, ui0_size_fixed(frame->compact ? 48 : 64),
                                  ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  if (!frame->minimal_toolbar || input->viewport.w >= 390)
  {
    ids->bold = editorview0_add_box(&frame->layout, "editorview.toolbar.bold", ids->toolbar,
                                    UI0Axis_X, ui0_size_fixed(frame->compact ? 34 : 60),
                                    ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
    ids->italic = editorview0_add_box(&frame->layout, "editorview.toolbar.italic", ids->toolbar,
                                      UI0Axis_X, ui0_size_fixed(frame->compact ? 34 : 60),
                                      ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  }
  if (!frame->minimal_toolbar)
  {
    ids->link = editorview0_add_box(&frame->layout, "editorview.toolbar.link", ids->toolbar,
                                    UI0Axis_X, ui0_size_fixed(frame->compact ? 48 : 60),
                                    ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
    ids->media = editorview0_add_box(&frame->layout, "editorview.toolbar.media", ids->toolbar,
                                     UI0Axis_X, ui0_size_fixed(frame->compact ? 56 : 68),
                                     ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
    ids->heading = editorview0_add_box(&frame->layout, "editorview.toolbar.heading", ids->toolbar,
                                       UI0Axis_X, ui0_size_fixed(frame->compact ? 40 : 86),
                                       ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
    ids->inline_code = editorview0_add_box(&frame->layout, "editorview.toolbar.inline_code", ids->toolbar,
                                           UI0Axis_X, ui0_size_fixed(frame->compact ? 52 : 96),
                                           ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  }
  ids->inline_menu = editorview0_add_box(&frame->layout, "editorview.toolbar.inline_menu", ids->toolbar,
                                         UI0Axis_X, ui0_size_fixed(frame->compact ? 52 : 68),
                                         ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  if (!frame->minimal_toolbar)
  {
    ids->block_menu = editorview0_add_box(&frame->layout, "editorview.toolbar.block_menu", ids->toolbar,
                                          UI0Axis_X, ui0_size_fixed(frame->compact ? 56 : 68),
                                          ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
    ids->table_menu = editorview0_add_box(&frame->layout, "editorview.toolbar.table_menu", ids->toolbar,
                                          UI0Axis_X, ui0_size_fixed(frame->compact ? 56 : 68),
                                          ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  }
  if (!frame->compact)
  {
    ids->mode = editorview0_add_box(&frame->layout, "editorview.toolbar.mode", ids->toolbar,
                                    UI0Axis_X, ui0_size_fill(1, 100, UI0LayoutNoMax),
                                    ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  }
  ids->open_find = editorview0_add_box(&frame->layout, "editorview.toolbar.find", ids->toolbar,
                                       UI0Axis_X, ui0_size_fixed(frame->compact ? 50 : 68),
                                       ui0_size_fixed(button_h), none, 0, UI0BoxFlag_Clip);
  if (input->find_open)
  {
    ids->find = editorview0_add_box(&frame->layout, "editorview.find", ids->root,
                                    frame->compact ? UI0Axis_Y : UI0Axis_X,
                                    fixed_full_width, ui0_size_fixed(find_height),
                                    ui0_insets_xy(6, 5), control_gap, UI0BoxFlag_Clip);
    if (frame->compact)
    {
      ids->find_search_row = editorview0_add_box(&frame->layout, "editorview.find.search_row",
                                                 ids->find, UI0Axis_X, fill_width,
                                                 ui0_size_fixed(36), none, control_gap, UI0BoxFlag_Clip);
      ids->find_replace_row = editorview0_add_box(&frame->layout, "editorview.find.replace_row",
                                                  ids->find, UI0Axis_X, fill_width,
                                                  ui0_size_fixed(36), none, control_gap, UI0BoxFlag_Clip);
    }
    else
    {
      ids->find_search_row = ids->find;
      ids->find_replace_row = ids->find;
    }
    ids->find_input = editorview0_add_box(&frame->layout, "editorview.find.input",
                                          ids->find_search_row, UI0Axis_X,
                                          ui0_size_fill(3, 100, UI0LayoutNoMax),
                                          ui0_size_fixed(34), none, 0, UI0BoxFlag_Clip);
    ids->find_previous = editorview0_add_box(&frame->layout, "editorview.find.previous",
                                             ids->find_search_row, UI0Axis_X,
                                             ui0_size_fixed(frame->compact ? 48 : 56),
                                             ui0_size_fixed(34), none, 0, UI0BoxFlag_Clip);
    ids->find_next = editorview0_add_box(&frame->layout, "editorview.find.next",
                                         ids->find_search_row, UI0Axis_X,
                                         ui0_size_fixed(frame->compact ? 48 : 56),
                                         ui0_size_fixed(34), none, 0, UI0BoxFlag_Clip);
    ids->replace_input = editorview0_add_box(&frame->layout, "editorview.find.replace_input",
                                             ids->find_replace_row, UI0Axis_X,
                                             ui0_size_fill(2, 100, UI0LayoutNoMax),
                                             ui0_size_fixed(34), none, 0, UI0BoxFlag_Clip);
    ids->replace_one = editorview0_add_box(&frame->layout, "editorview.find.replace_one",
                                           ids->find_replace_row, UI0Axis_X,
                                           ui0_size_fixed(72), ui0_size_fixed(34),
                                           none, 0, UI0BoxFlag_Clip);
    ids->replace_all = editorview0_add_box(&frame->layout, "editorview.find.replace_all",
                                           ids->find_replace_row, UI0Axis_X,
                                           ui0_size_fixed(56), ui0_size_fixed(34),
                                           none, 0, UI0BoxFlag_Clip);
    ids->close_find = editorview0_add_box(&frame->layout, "editorview.find.close",
                                          ids->find_search_row, UI0Axis_X,
                                          ui0_size_fixed(52), ui0_size_fixed(34),
                                          none, 0, UI0BoxFlag_Clip);
  }

  ids->document = editorview0_add_box(&frame->layout, "editorview.document",
                                      ids->root, UI0Axis_Y, fixed_full_width,
                                      fill_height, ui0_insets_all(0), 0, UI0BoxFlag_Clip);
  ids->status = editorview0_add_box(&frame->layout, "editorview.status",
                                    ids->root, UI0Axis_X, fixed_full_width,
                                    ui0_size_fixed(28), ui0_insets_xy(8, 3),
                                    8, UI0BoxFlag_Clip);
  ids->status_text = editorview0_add_box(&frame->layout, "editorview.status.text",
                                         ids->status, UI0Axis_X,
                                         ui0_size_fill(1, 80, UI0LayoutNoMax),
                                         ui0_size_fixed(22), none, 0, UI0BoxFlag_Clip);
  ids->status_mode = editorview0_add_box(&frame->layout, "editorview.status.mode",
                                         ids->status, UI0Axis_X,
                                         ui0_size_fixed(124), ui0_size_fixed(22),
                                         none, 0, UI0BoxFlag_Clip);

  if (frame->layout.error_flags != UI0LayoutError_None ||
      !ui0_layout_solve(&frame->layout, ids->root, input->viewport))
  {
    frame->error_flags |= EditorView0Error_Layout;
    return 0;
  }
  frame->header_rect = frame->layout.boxes[ids->header].rect;
  frame->toolbar_rect = frame->layout.boxes[ids->toolbar].rect;
  frame->find_rect = ids->find == UI0LayoutInvalidIndex
                       ? ui0_rect(0, 0, 0, 0)
                       : frame->layout.boxes[ids->find].rect;
  frame->document_rect = frame->layout.boxes[ids->document].content_rect;
  frame->status_rect = frame->layout.boxes[ids->status].rect;
  return 1;
}

void
editorview0_state_init(EditorView0State *state)
{
  if (!state)
  {
    return;
  }
  memset(state, 0, sizeof(*state));
  ui0_signal_context_init(&state->signals);
  ui0_text_input_state_init(&state->find_text_state);
  ui0_text_input_state_init(&state->replace_text_state);
  state->initialized = 1;
}

UI0B32
editorview0_storage_is_valid(const EditorView0Storage *storage)
{
  return storage && storage->layout_boxes &&
         storage->layout_box_capacity >= EDITORVIEW0_MIN_LAYOUT_BOXES &&
         storage->signal_records &&
         storage->signal_record_capacity >= EDITORVIEW0_MIN_SIGNAL_RECORDS &&
         storage->control_records &&
         storage->control_record_capacity >= EDITORVIEW0_MIN_CONTROL_RECORDS &&
         storage->text_input_records &&
         storage->text_input_record_capacity >= EDITORVIEW0_MIN_TEXT_INPUT_RECORDS &&
         storage->draw_commands &&
         storage->draw_command_capacity >= EDITORVIEW0_MIN_DRAW_COMMANDS &&
         storage->label_records &&
         storage->label_record_capacity >= EDITORVIEW0_MIN_LABEL_RECORDS;
}

EditorView0FrameInput
editorview0_frame_input_defaults(UI0Rect viewport)
{
  EditorView0FrameInput input;
  memset(&input, 0, sizeof(input));
  input.frame_index = 1;
  input.viewport = viewport;
  input.appearance = EditorView0Appearance_Light;
  input.title = "Untitled";
  input.subtitle = "Rich text editor";
  input.status = "Ready";
  input.mode_label = "Live preview";
  input.can_save = 1;
  return input;
}

UI0B32
editorview0_build_frame(EditorView0State *state,
                        const EditorView0FrameInput *input,
                        const EditorView0Storage *storage,
                        EditorView0Frame *out_frame)
{
  EditorView0LayoutIds ids;
  UI0ControlFlags disabled;
  UI0ControlResult result;
  UI0ControlSpec surface_spec;
  UI0TextInputSpec text_spec;
  UI0TextInputResult text_result;
  UI0TextInputBuffer find_buffer;
  UI0TextInputBuffer replace_buffer;
  const char *title;
  const char *subtitle;
  const char *status;
  const char *mode;

  if (!out_frame)
  {
    return 0;
  }
  memset(out_frame, 0, sizeof(*out_frame));
  if (!state || !input || !editorview0_storage_is_valid(storage) ||
      input->viewport.w < 280 || input->viewport.h < 340 ||
      input->appearance < EditorView0Appearance_Light ||
      input->appearance > EditorView0Appearance_HighContrast)
  {
    out_frame->error_flags = EditorView0Error_BadInput;
    return 0;
  }
  if (!state->initialized)
  {
    editorview0_state_init(state);
  }
  if (input->find_open &&
      (!ui0_text_input_buffer_is_valid(&input->find_buffer) ||
       !ui0_text_input_buffer_is_valid(&input->replace_buffer)))
  {
    out_frame->error_flags = EditorView0Error_BadInput;
    return 0;
  }

  memset(storage->label_records, 0,
         (size_t)storage->label_record_capacity * sizeof(storage->label_records[0]));
  out_frame->viewport = input->viewport;
  out_frame->compact = input->viewport.w < 1080;
  out_frame->minimal_toolbar = input->viewport.w < 760;
  out_frame->labels = storage->label_records;
  out_frame->resolved_theme = editorview0_resolve_theme(input->appearance);
  out_frame->draw_theme = ui0_draw_theme_from_resolved(&out_frame->resolved_theme);

  ui0_layout_begin(&out_frame->layout,
                   storage->layout_boxes,
                   storage->layout_box_capacity);
  if (!editorview0_build_layout(input, out_frame, &ids))
  {
    return 0;
  }

  ui0_signal_begin_frame(&state->signals,
                         input->input,
                         storage->signal_records,
                         storage->signal_record_capacity);
  ui0_signal_set_root(&state->signals, UI0RootKind_Normal, input->viewport, 1);
  ui0_signal_resolve_roots(&state->signals);

  ui0_control_context_init(&out_frame->controls);
  ui0_control_begin_frame(&out_frame->controls,
                          storage->control_records,
                          storage->control_record_capacity);
  out_frame->controls.style = ui0_control_style_from_resolved(&out_frame->resolved_theme);
  ui0_text_input_context_init(&out_frame->text_inputs);
  ui0_text_input_begin_frame(&out_frame->text_inputs,
                             storage->text_input_records,
                             storage->text_input_record_capacity);
  out_frame->text_inputs.style = ui0_text_input_style_from_resolved(&out_frame->resolved_theme);

  surface_spec = editorview0_control_spec("editorview.header.surface", ids.header, "", UI0Control_None);
  ui0_surface(&out_frame->controls, &out_frame->layout, surface_spec);
  title = editorview0_text_or(input->title, "Untitled");
  subtitle = editorview0_text_or(input->subtitle, "Rich text editor");
  status = editorview0_text_or(input->status, input->dirty ? "Unsaved changes" : "Ready");
  mode = editorview0_text_or(input->mode_label, input->read_only ? "Read only" : "Live preview");
  editorview0_label(out_frame, storage, "editorview.header.title.label", ids.title, title);
  editorview0_label(out_frame, storage, "editorview.header.subtitle.label", ids.subtitle, subtitle);
  if (input->dirty)
  {
    editorview0_label(out_frame, storage, "editorview.header.dirty.label", ids.dirty, "Unsaved");
  }

  surface_spec = editorview0_control_spec("editorview.toolbar.surface", ids.toolbar, "", UI0Control_None);
  ui0_toolbar_row(&out_frame->controls, &out_frame->layout, surface_spec);
  disabled = (!input->can_save || input->read_only) ? UI0Control_Disabled : UI0Control_None;
  result = editorview0_button(state, out_frame, storage, "editorview.action.save", ids.save,
                              "Save", UI0Control_Primary | disabled);
  editorview0_take_action(out_frame, result, EditorView0Action_Save);
  result = editorview0_button(state, out_frame, storage, "editorview.action.undo", ids.undo,
                              "Undo", input->can_undo ? UI0Control_None : UI0Control_Disabled);
  editorview0_take_action(out_frame, result, EditorView0Action_Undo);
  result = editorview0_button(state, out_frame, storage, "editorview.action.redo", ids.redo,
                              "Redo", input->can_redo ? UI0Control_None : UI0Control_Disabled);
  editorview0_take_action(out_frame, result, EditorView0Action_Redo);
  disabled = input->read_only ? UI0Control_Disabled : UI0Control_None;
  if (ids.bold != UI0LayoutInvalidIndex)
  {
    result = editorview0_button(state, out_frame, storage, "editorview.action.bold", ids.bold,
                                out_frame->compact ? "B" : "Bold",
                                disabled | (input->bold_selected ? UI0Control_Selected : UI0Control_None));
    editorview0_take_action(out_frame, result, EditorView0Action_Bold);
  }
  if (ids.italic != UI0LayoutInvalidIndex)
  {
    result = editorview0_button(state, out_frame, storage, "editorview.action.italic", ids.italic,
                                out_frame->compact ? "I" : "Italic",
                                disabled | (input->italic_selected ? UI0Control_Selected : UI0Control_None));
    editorview0_take_action(out_frame, result, EditorView0Action_Italic);
  }
  if (!out_frame->minimal_toolbar)
  {
    result = editorview0_button(state, out_frame, storage, "editorview.action.link", ids.link,
                                "Link", disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_Link);
    result = editorview0_button(state, out_frame, storage, "editorview.action.media", ids.media,
                                "Media", disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_Media);
    result = editorview0_button(state, out_frame, storage, "editorview.action.heading", ids.heading,
                                out_frame->compact ? "H1" : "Heading",
                                disabled | (input->heading_selected ? UI0Control_Selected : UI0Control_None));
    editorview0_take_action(out_frame, result, EditorView0Action_Heading);
    result = editorview0_button(state, out_frame, storage, "editorview.action.inline_code", ids.inline_code,
                                out_frame->compact ? "Code" : "Inline code",
                                disabled | (input->inline_code_selected ? UI0Control_Selected : UI0Control_None));
    editorview0_take_action(out_frame, result, EditorView0Action_InlineCode);
  }
  result = editorview0_button(state, out_frame, storage, "editorview.action.inline_menu", ids.inline_menu,
                              "More", disabled);
  editorview0_take_action(out_frame, result, EditorView0Action_InlineMenu);
  if (!out_frame->minimal_toolbar)
  {
    result = editorview0_button(state, out_frame, storage, "editorview.action.block_menu", ids.block_menu,
                                "Block", disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_BlockMenu);
    result = editorview0_button(state, out_frame, storage, "editorview.action.table_menu", ids.table_menu,
                                "Table", disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_TableMenu);
  }
  if (!out_frame->compact)
  {
    editorview0_label(out_frame, storage, "editorview.toolbar.mode.label", ids.mode, mode);
  }
  result = editorview0_button(state, out_frame, storage, "editorview.action.open_find", ids.open_find,
                              "Find", input->find_open ? UI0Control_Selected : UI0Control_None);
  editorview0_take_action(out_frame, result, EditorView0Action_OpenFind);
  if (input->find_open)
  {
    find_buffer = input->find_buffer;
    replace_buffer = input->replace_buffer;
    surface_spec = editorview0_control_spec("editorview.find.surface", ids.find, "", UI0Control_None);
    ui0_surface(&out_frame->controls, &out_frame->layout, surface_spec);
    memset(&text_spec, 0, sizeof(text_spec));
    text_spec.id = ui0_id_from_string("editorview.find.text");
    text_spec.box_index = ids.find_input;
    text_spec.root = UI0RootKind_Normal;
    text_spec.flags = input->find_busy ?
                        UI0TextInput_Disabled : UI0TextInput_None;
    text_spec.placeholder = "Find";
    text_spec.placeholder_len = 4;
    text_spec.frame_input = input->find_input;
    text_result = ui0_text_input(&out_frame->text_inputs,
                                 &state->signals,
                                 &out_frame->layout,
                                 text_spec,
                                 &find_buffer,
                                 &state->find_text_state);
    editorview0_push_label(out_frame, storage, text_spec.id,
                           *input->find_buffer.length > 0 ? input->find_buffer.data : text_spec.placeholder,
                           *input->find_buffer.length > 0 ? *input->find_buffer.length : text_spec.placeholder_len);
    if (ui0_signal_has(text_result.signal, UI0Signal_Pressed))
      out_frame->actions |= EditorView0Action_FocusFind;
    if (text_result.edited) out_frame->actions |= EditorView0Action_FindEdited;
    if (text_result.committed) out_frame->actions |= EditorView0Action_FindCommitted;

    result = editorview0_button(state, out_frame, storage, "editorview.action.find_previous",
                                ids.find_previous, "Prev",
                                input->can_find_previous && !input->find_busy ?
                                  UI0Control_None : UI0Control_Disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_FindPrevious);
    result = editorview0_button(state, out_frame, storage, "editorview.action.find_next",
                                ids.find_next, "Next",
                                input->can_find_next && !input->find_busy ?
                                  UI0Control_None : UI0Control_Disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_FindNext);

    memset(&text_spec, 0, sizeof(text_spec));
    text_spec.id = ui0_id_from_string("editorview.replace.text");
    text_spec.box_index = ids.replace_input;
    text_spec.root = UI0RootKind_Normal;
    text_spec.flags = (input->read_only || input->find_busy) ?
                        UI0TextInput_Disabled : UI0TextInput_None;
    text_spec.placeholder = "Replace";
    text_spec.placeholder_len = 7;
    text_spec.frame_input = input->replace_input;
    text_result = ui0_text_input(&out_frame->text_inputs,
                                 &state->signals,
                                 &out_frame->layout,
                                 text_spec,
                                 &replace_buffer,
                                 &state->replace_text_state);
    editorview0_push_label(out_frame, storage, text_spec.id,
                           *input->replace_buffer.length > 0 ? input->replace_buffer.data : text_spec.placeholder,
                           *input->replace_buffer.length > 0 ? *input->replace_buffer.length : text_spec.placeholder_len);
    if (ui0_signal_has(text_result.signal, UI0Signal_Pressed))
      out_frame->actions |= EditorView0Action_FocusReplace;
    if (text_result.edited) out_frame->actions |= EditorView0Action_ReplaceEdited;

    disabled = (!input->can_replace || input->read_only || input->find_busy) ?
                 UI0Control_Disabled : UI0Control_None;
    result = editorview0_button(state, out_frame, storage, "editorview.action.replace_one",
                                ids.replace_one, "Replace", disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_ReplaceOne);
    disabled = (!input->can_replace_all || input->read_only || input->find_busy) ?
                 UI0Control_Disabled : UI0Control_None;
    result = editorview0_button(state, out_frame, storage, "editorview.action.replace_all",
                                ids.replace_all, "All", disabled);
    editorview0_take_action(out_frame, result, EditorView0Action_ReplaceAll);
    result = editorview0_button(state, out_frame, storage, "editorview.action.close_find",
                                ids.close_find, "Close", UI0Control_Quiet);
    editorview0_take_action(out_frame, result, EditorView0Action_CloseFind);
  }

  surface_spec = editorview0_control_spec("editorview.document.surface", ids.document, "", UI0Control_None);
  ui0_surface(&out_frame->controls, &out_frame->layout, surface_spec);
  surface_spec = editorview0_control_spec("editorview.status.surface", ids.status, "", UI0Control_None);
  ui0_surface(&out_frame->controls, &out_frame->layout, surface_spec);
  editorview0_label(out_frame, storage, "editorview.status.text.label", ids.status_text, status);
  editorview0_label(out_frame, storage, "editorview.status.mode.label", ids.status_mode, mode);

  ui0_signal_end_frame(&state->signals);
  ui0_draw_context_init(&out_frame->draw);
  ui0_draw_begin_frame(&out_frame->draw,
                       storage->draw_commands,
                       storage->draw_command_capacity,
                       out_frame->draw_theme);
  ui0_draw_set_text_caret_visible(&out_frame->draw,
                                  ((input->frame_index / 30u) & 1u) == 0u);
  ui0_draw_controls(&out_frame->draw,
                    out_frame->controls.records,
                    out_frame->controls.record_count);
  ui0_text_input_draw_records(&out_frame->draw,
                              out_frame->text_inputs.records,
                              out_frame->text_inputs.record_count);

  if (state->signals.error_flags != UI0SignalError_None)
    out_frame->error_flags |= EditorView0Error_Signal;
  if (out_frame->controls.error_flags != UI0ControlError_None)
    out_frame->error_flags |= EditorView0Error_Control;
  if (out_frame->text_inputs.error_flags != UI0TextInputError_None)
    out_frame->error_flags |= EditorView0Error_TextInput;
  if (out_frame->draw.error_flags != UI0DrawError_None)
    out_frame->error_flags |= EditorView0Error_Draw;

  out_frame->valid = out_frame->error_flags == EditorView0Error_None;
  return out_frame->valid;
}

UI0B32
editorview0_action_has(const EditorView0Frame *frame,
                       EditorView0ActionFlags action)
{
  return frame && action != EditorView0Action_None &&
         (frame->actions & action) == action;
}

const EditorView0LabelRecord *
editorview0_label_for_id(const EditorView0Frame *frame, UI0ID id)
{
  UI0S32 index;
  if (!frame || !frame->labels || id == 0)
  {
    return 0;
  }
  for (index = 0; index < frame->label_count; ++index)
  {
    if (frame->labels[index].id == id)
    {
      return &frame->labels[index];
    }
  }
  return 0;
}

const UI0ControlRecord *
editorview0_control_for_id(const EditorView0Frame *frame, UI0ID id)
{
  UI0S32 index;
  if (!frame || !frame->valid || !frame->controls.records || id == 0)
  {
    return 0;
  }
  for (index = 0; index < frame->controls.record_count; ++index)
  {
    if (frame->controls.records[index].id == id)
    {
      return &frame->controls.records[index];
    }
  }
  return 0;
}

const UI0TextInputRecord *
editorview0_text_input_for_id(const EditorView0Frame *frame, UI0ID id)
{
  UI0S32 index;
  if (!frame || !frame->valid || !frame->text_inputs.records || id == 0)
  {
    return 0;
  }
  for (index = 0; index < frame->text_inputs.record_count; ++index)
  {
    if (frame->text_inputs.records[index].id == id)
    {
      return &frame->text_inputs.records[index];
    }
  }
  return 0;
}
PresentationEngineRect
editorview0_document_viewport(const EditorView0Frame *frame)
{
  PresentationEngineRect result = {0, 0, 0, 0};
  if (frame && frame->valid)
  {
    result.x = frame->document_rect.x;
    result.y = frame->document_rect.y;
    result.w = frame->document_rect.w;
    result.h = frame->document_rect.h;
  }
  return result;
}

UI0B32
editorview0_document_frame_fits(const EditorView0Frame *view,
                                const EditorHeadlessUiFrame *document)
{
  U32 row_index;
  PresentationEngineRect expected;
  if (!view || !view->valid || !document || !document->valid)
  {
    return 0;
  }
  expected = editorview0_document_viewport(view);
  if (document->flow.viewport_rect.x != expected.x ||
      document->flow.viewport_rect.y != expected.y ||
      document->flow.viewport_rect.w != expected.w ||
      document->flow.viewport_rect.h != expected.h ||
      document->row_count != document->flow.row_count ||
      (document->row_count > 0 && (!document->rows || !document->flow.rows)))
  {
    return 0;
  }
  for (row_index = 0; row_index < document->flow.row_count; ++row_index)
  {
    const PresentationEngineBlockFlowRow *row = &document->flow.rows[row_index];
    if (row->source_end < row->source_start ||
        row->visible_end < row->visible_start ||
        row->row_rect.x < expected.x || row->row_rect.y < expected.y ||
        row->row_rect.x + row->row_rect.w > expected.x + expected.w ||
        row->row_rect.y + row->row_rect.h > expected.y + expected.h)
    {
      return 0;
    }
  }
  return 1;
}
