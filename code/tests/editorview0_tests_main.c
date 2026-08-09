#include "editorview0.h"

#include <stdio.h>
#include <string.h>

typedef struct TestHarness
{
  EditorView0State state;
  UI0LayoutBox layout_boxes[48];
  UI0SignalRecord signal_records[48];
  UI0ControlRecord control_records[48];
  UI0TextInputRecord text_input_records[8];
  UI0DrawCommand draw_commands[256];
  EditorView0LabelRecord label_records[48];
  EditorView0Storage storage;
  char find_text[128];
  UI0S32 find_length;
  char replace_text[128];
  UI0S32 replace_length;
} TestHarness;

static int checks;
static int failures;

#define CHECK(condition, message)                                                \
  do                                                                            \
  {                                                                             \
    checks += 1;                                                                \
    if (!(condition))                                                           \
    {                                                                           \
      failures += 1;                                                            \
      fprintf(stderr, "FAIL: %s (%s:%d)\n", message, __FILE__, __LINE__);       \
    }                                                                           \
  } while (0)

static void
harness_init(TestHarness *harness)
{
  memset(harness, 0, sizeof(*harness));
  editorview0_state_init(&harness->state);
  harness->storage.layout_boxes = harness->layout_boxes;
  harness->storage.layout_box_capacity = 48;
  harness->storage.signal_records = harness->signal_records;
  harness->storage.signal_record_capacity = 48;
  harness->storage.control_records = harness->control_records;
  harness->storage.control_record_capacity = 48;
  harness->storage.text_input_records = harness->text_input_records;
  harness->storage.text_input_record_capacity = 8;
  harness->storage.draw_commands = harness->draw_commands;
  harness->storage.draw_command_capacity = 256;
  harness->storage.label_records = harness->label_records;
  harness->storage.label_record_capacity = 48;
}

static EditorView0FrameInput
harness_input(TestHarness *harness, UI0S32 width, UI0S32 height)
{
  EditorView0FrameInput input = editorview0_frame_input_defaults(ui0_rect(0, 0, width, height));
  input.title = "Quarterly notes";
  input.subtitle = "Product strategy";
  input.status = "12 words";
  input.mode_label = "Live preview";
  input.can_undo = 1;
  input.can_redo = 1;
  input.find_buffer.data = harness->find_text;
  input.find_buffer.length = &harness->find_length;
  input.find_buffer.cap = (UI0S32)sizeof(harness->find_text);
  input.replace_buffer.data = harness->replace_text;
  input.replace_buffer.length = &harness->replace_length;
  input.replace_buffer.cap = (UI0S32)sizeof(harness->replace_text);
  return input;
}

static const UI0ControlRecord *
control_for_id(const EditorView0Frame *frame, UI0ID id)
{
  return editorview0_control_for_id(frame, id);
}

static UI0U64
hash_mix(UI0U64 hash, UI0U64 value)
{
  UI0S32 index;
  for (index = 0; index < 8; ++index)
  {
    hash ^= (value >> (index * 8)) & 0xffu;
    hash *= 1099511628211ull;
  }
  return hash;
}

static UI0U64
frame_hash(const EditorView0Frame *frame)
{
  char layout_text[16384];
  char control_text[16384];
  char draw_text[32768];
  UI0LayoutDump layout_dump;
  UI0ControlDump control_dump;
  UI0DrawDump draw_dump;
  UI0U64 hash = 1469598103934665603ull;
  memset(&layout_dump, 0, sizeof(layout_dump));
  memset(&control_dump, 0, sizeof(control_dump));
  memset(&draw_dump, 0, sizeof(draw_dump));
  layout_dump.data = layout_text;
  layout_dump.cap = (UI0U32)sizeof(layout_text);
  control_dump.data = control_text;
  control_dump.cap = (UI0U32)sizeof(control_text);
  draw_dump.data = draw_text;
  draw_dump.cap = (UI0U32)sizeof(draw_text);
  ui0_layout_dump(&frame->layout, &layout_dump);
  ui0_control_dump(&frame->controls, &control_dump);
  ui0_draw_dump(&frame->draw, &draw_dump);
  hash = hash_mix(hash, layout_dump.hash);
  hash = hash_mix(hash, control_dump.hash);
  hash = hash_mix(hash, draw_dump.hash);
  hash = hash_mix(hash, (UI0U64)frame->document_rect.x);
  hash = hash_mix(hash, (UI0U64)frame->document_rect.y);
  hash = hash_mix(hash, (UI0U64)frame->document_rect.w);
  hash = hash_mix(hash, (UI0U64)frame->document_rect.h);
  return hash;
}

static void
test_wide_light_frame(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  const EditorView0LabelRecord *label;
  harness_init(&harness);
  input = harness_input(&harness, 1280, 800);
  input.dirty = 1;
  CHECK(editorview0_storage_is_valid(&harness.storage), "complete caller storage accepted");
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "wide light frame builds");
  CHECK(frame.valid && !frame.compact && !frame.minimal_toolbar,
        "wide frame is valid and exposes the complete toolbar");
  CHECK(frame.document_rect.w > 1000 && frame.document_rect.h > 500,
        "wide document surface keeps the dominant area");
  CHECK(frame.controls.record_count >= 18, "wide chrome is composed through UI0 controls");
  CHECK(frame.draw.command_count > frame.controls.record_count,
        "wide chrome resolves to UI0 draw commands");
  CHECK(frame.resolved_theme.kind == UI0ThemeKind_Light, "light appearance resolves through UI0");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.media")) != 0,
        "wide toolbar includes Media");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.inline_code")) != 0,
        "wide toolbar includes inline code");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.table_menu")) != 0,
        "wide toolbar includes table editing");
  label = editorview0_label_for_id(&frame, ui0_id_from_string("editorview.header.title.label"));
  CHECK(label && label->text_length == 15 && memcmp(label->text, "Quarterly notes", 15) == 0,
        "host can resolve shared title text by UI0 source id");
  CHECK(editorview0_label_for_id(&frame, 0) == 0, "zero label id is rejected");
  CHECK(editorview0_control_for_id(&frame, 0) == 0,
        "zero control id is rejected");
  CHECK(editorview0_text_input_for_id(&frame, ui0_id_from_string("editorview.find.text")) == 0,
        "closed Find has no stale text-input record");
}

static void
test_compact_find_frame(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  harness_init(&harness);
  input = harness_input(&harness, 360, 640);
  input.find_open = 1;
  input.can_find_previous = 1;
  input.can_find_next = 1;
  input.can_replace = 1;
  input.can_replace_all = 1;
  input.appearance = EditorView0Appearance_Dark;
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "compact dark find frame builds");
  CHECK(frame.compact, "narrow viewport selects compact composition");
  CHECK(frame.find_rect.h == 88, "compact find and replace uses two bounded rows");
  CHECK(frame.text_inputs.record_count == 2, "find and replace fields use UI0 text inputs");
  CHECK(editorview0_text_input_for_id(&frame,
        ui0_id_from_string("editorview.find.text")) != 0,
        "host can resolve the shared Find field for native accessibility");
  CHECK(frame.layout.error_flags == UI0LayoutError_None, "compact layout has no UI0 errors");
  CHECK(frame.document_rect.w > 0 && frame.document_rect.h >= 120,
        "compact layout preserves a usable document surface");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.link")) == 0,
        "compact layout removes non-critical link chrome instead of overflowing");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.save")) != 0,
        "compact layout retains the critical Save action");
  input.frame_index += 1;
  input.find_busy = 1;
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "busy Find frame builds");
  const UI0TextInputRecord *find_input =
    editorview0_text_input_for_id(
      &frame, ui0_id_from_string("editorview.find.text"));
  const UI0TextInputRecord *replace_input =
    editorview0_text_input_for_id(
      &frame, ui0_id_from_string("editorview.replace.text"));
  const UI0ControlRecord *previous =
    editorview0_control_for_id(
      &frame, ui0_id_from_string("editorview.action.find_previous"));
  const UI0ControlRecord *replace_all =
    editorview0_control_for_id(
      &frame, ui0_id_from_string("editorview.action.replace_all"));
  CHECK(find_input &&
        (find_input->input_flags & UI0TextInput_Disabled) != 0,
        "busy Find disables the shared query field");
  CHECK(replace_input &&
        (replace_input->input_flags & UI0TextInput_Disabled) != 0,
        "busy Find disables the shared replacement field");
  CHECK(previous &&
        (previous->control_flags & UI0Control_Disabled) != 0,
        "busy Find disables match navigation");
  CHECK(replace_all &&
        (replace_all->control_flags & UI0Control_Disabled) != 0,
        "busy Find disables duplicate Replace All submission");
}

static void
test_medium_toolbar_frame(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  harness_init(&harness);
  input = harness_input(&harness, 820, 640);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "medium editor frame builds");
  CHECK(frame.compact && !frame.minimal_toolbar,
        "medium editor uses compact labels with the complete action set");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.link")) != 0,
        "medium toolbar retains Link");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.media")) != 0,
        "medium toolbar retains Media");
  CHECK(control_for_id(&frame, ui0_id_from_string("editorview.action.table_menu")) != 0,
        "medium toolbar retains table editing");
}

static void
test_semantic_appearances(void)
{
  TestHarness light_harness;
  TestHarness dark_harness;
  TestHarness contrast_harness;
  EditorView0FrameInput input;
  EditorView0Frame light;
  EditorView0Frame dark;
  EditorView0Frame contrast;
  harness_init(&light_harness);
  harness_init(&dark_harness);
  harness_init(&contrast_harness);
  input = harness_input(&light_harness, 960, 700);
  CHECK(editorview0_build_frame(&light_harness.state, &input, &light_harness.storage, &light),
        "light appearance builds");
  input = harness_input(&dark_harness, 960, 700);
  input.appearance = EditorView0Appearance_Dark;
  CHECK(editorview0_build_frame(&dark_harness.state, &input, &dark_harness.storage, &dark),
        "dark appearance builds");
  input = harness_input(&contrast_harness, 960, 700);
  input.appearance = EditorView0Appearance_HighContrast;
  CHECK(editorview0_build_frame(&contrast_harness.state, &input, &contrast_harness.storage, &contrast),
        "high-contrast appearance builds");
  CHECK(light.draw_theme.surface_fill != dark.draw_theme.surface_fill,
        "light and dark appearances resolve distinct semantic surfaces");
  CHECK(contrast.resolved_theme.colors[UI0ColorRole_Surface] == UI0_COLOR_RGB(0, 0, 0),
        "high contrast surface is semantic black");
  CHECK(contrast.resolved_theme.colors[UI0ColorRole_TextPrimary] == UI0_COLOR_RGB(255, 255, 255),
        "high contrast primary text is semantic white");
  CHECK(contrast.resolved_theme.colors[UI0ColorRole_Focus] == UI0_COLOR_RGB(255, 226, 0),
        "high contrast focus is independently visible");
  CHECK(frame_hash(&light) != frame_hash(&dark) && frame_hash(&dark) != frame_hash(&contrast),
        "appearance outputs have distinct deterministic command hashes");
}

static void
test_pointer_and_keyboard_actions(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  const UI0ControlRecord *save;
  UI0S32 x;
  UI0S32 y;
  harness_init(&harness);
  input = harness_input(&harness, 960, 700);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "initial interaction frame builds");
  save = control_for_id(&frame, ui0_id_from_string("editorview.action.save"));
  CHECK(save != 0, "Save control is discoverable");
  x = save ? save->rect.x + save->rect.w / 2 : 0;
  y = save ? save->rect.y + save->rect.h / 2 : 0;
  input.frame_index += 1;
  input.input = ui0_input_pointer(x, y, 1, 1, 0);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "pointer press frame builds");
  CHECK(!editorview0_action_has(&frame, EditorView0Action_Save),
        "press alone does not dispatch Save");
  input.frame_index += 1;
  input.input = ui0_input_pointer(x, y, 0, 0, 1);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "pointer release frame builds");
  CHECK(editorview0_action_has(&frame, EditorView0Action_Save),
        "pointer click dispatches host-owned Save action");

  harness_init(&harness);
  input = harness_input(&harness, 960, 700);
  input.input = ui0_input_keyboard(0, 1, 0);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "keyboard traversal frame builds");
  CHECK(harness.state.signals.focus_id == ui0_id_from_string("editorview.action.save"),
        "first keyboard tab stop is Save");
  input.frame_index += 1;
  input.input = ui0_input_keyboard(1, 0, 0);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "keyboard activation frame builds");
  CHECK(editorview0_action_has(&frame, EditorView0Action_Save),
        "keyboard activation dispatches the same Save action");
}

static void
test_find_focus_actions(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  UI0Rect find_rect;
  UI0Rect replace_rect;
  harness_init(&harness);
  input = harness_input(&harness, 960, 700);
  input.find_open = 1;
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "find focus seed frame builds");
  CHECK(frame.text_inputs.record_count == 2, "find focus seed exposes both UI0 fields");
  find_rect = frame.text_inputs.records[0].rect;
  replace_rect = frame.text_inputs.records[1].rect;
  input.frame_index += 1;
  input.input = ui0_input_pointer(find_rect.x + 4, find_rect.y + 4, 1, 1, 0);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "find field press frame builds");
  CHECK(editorview0_action_has(&frame, EditorView0Action_FocusFind),
        "find field press returns a host focus action");
  input.frame_index += 1;
  input.input = ui0_input_pointer(find_rect.x + 4, find_rect.y + 4, 0, 0, 1);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "find field release frame builds");
  input.frame_index += 1;
  input.input = ui0_input_pointer(replace_rect.x + 4, replace_rect.y + 4, 1, 1, 0);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "replace field press frame builds");
  CHECK(editorview0_action_has(&frame, EditorView0Action_FocusReplace),
        "replace field press returns a host focus action");
}

static void
test_find_text_editing(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  const EditorView0LabelRecord *label;
  harness_init(&harness);
  input = harness_input(&harness, 960, 700);
  input.find_open = 1;
  input.can_find_next = 1;
  harness.state.signals.focus_id = ui0_id_from_string("editorview.find.text");
  input.find_input.text = "needle";
  input.find_input.text_len = 6;
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "focused find edit frame builds");
  CHECK(harness.find_length == 6 && memcmp(harness.find_text, "needle", 6) == 0,
        "UI0 text input edits caller-owned find storage");
  CHECK(editorview0_action_has(&frame, EditorView0Action_FindEdited),
        "find edit is surfaced as a neutral host action");
  label = editorview0_label_for_id(&frame, ui0_id_from_string("editorview.find.text"));
  CHECK(label && label->text_length == 6 && memcmp(label->text, "needle", 6) == 0,
        "edited find text remains renderable without a local widget fallback");

  input.frame_index += 1;
  memset(&input.find_input, 0, sizeof(input.find_input));
  input.find_input.commit_pressed = 1;
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "find commit frame builds");
  CHECK(editorview0_action_has(&frame, EditorView0Action_FindCommitted),
        "find commit is surfaced separately from editing");
}

static void
test_disabled_save(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  const UI0ControlRecord *save;
  harness_init(&harness);
  input = harness_input(&harness, 960, 700);
  input.can_save = 0;
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "disabled Save frame builds");
  save = control_for_id(&frame, ui0_id_from_string("editorview.action.save"));
  CHECK(save && (save->state & UI0ControlState_Disabled), "Save exposes semantic disabled state");
  harness.state.signals.focus_id = ui0_id_from_string("editorview.action.save");
  input.frame_index += 1;
  input.input = ui0_input_keyboard(1, 0, 0);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "disabled Save activation frame builds");
  CHECK(!editorview0_action_has(&frame, EditorView0Action_Save),
        "disabled Save cannot dispatch through keyboard activation");
}

static void
test_document_composition_contract(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  EditorHeadlessUiFrame document;
  EditorHeadlessUiRow editor_row;
  PresentationEngineBlockFlowRow flow_row;
  PresentationEngineRect viewport;
  harness_init(&harness);
  input = harness_input(&harness, 960, 700);
  CHECK(editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "document composition frame builds");
  viewport = editorview0_document_viewport(&frame);
  CHECK(viewport.x == frame.document_rect.x && viewport.y == frame.document_rect.y &&
        viewport.w == frame.document_rect.w && viewport.h == frame.document_rect.h,
        "Editor0 receives the exact bounded document viewport");
  memset(&document, 0, sizeof(document));
  memset(&editor_row, 0, sizeof(editor_row));
  memset(&flow_row, 0, sizeof(flow_row));
  document.valid = 1;
  document.row_count = 1;
  document.rows = &editor_row;
  document.flow.valid = 1;
  document.flow.viewport_rect = viewport;
  document.flow.row_count = 1;
  document.flow.rows = &flow_row;
  flow_row.source_start = 0;
  flow_row.source_end = 4;
  flow_row.visible_start = 0;
  flow_row.visible_end = 4;
  flow_row.row_rect = viewport;
  flow_row.row_rect.h = 24;
  flow_row.content_rect = flow_row.row_rect;
  CHECK(editorview0_document_frame_fits(&frame, &document),
        "matching Editor0 frame is accepted by composition boundary");
  flow_row.row_rect.x = viewport.x - 1;
  CHECK(!editorview0_document_frame_fits(&frame, &document),
        "Editor0 row outside the owned surface is rejected");
  flow_row.row_rect.x = viewport.x;
  document.flow.viewport_rect.w -= 1;
  CHECK(!editorview0_document_frame_fits(&frame, &document),
        "mismatched Editor0 viewport is rejected");
}

static void
test_invalid_inputs_and_capacity(void)
{
  TestHarness harness;
  EditorView0FrameInput input;
  EditorView0Frame frame;
  EditorView0Storage short_storage;
  harness_init(&harness);
  input = harness_input(&harness, 279, 700);
  CHECK(!editorview0_build_frame(&harness.state, &input, &harness.storage, &frame) &&
        (frame.error_flags & EditorView0Error_BadInput),
        "too-narrow viewport fails explicitly");
  input = harness_input(&harness, 960, 339);
  CHECK(!editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "too-short viewport fails explicitly");
  short_storage = harness.storage;
  short_storage.draw_command_capacity = EDITORVIEW0_MIN_DRAW_COMMANDS - 1;
  input = harness_input(&harness, 960, 700);
  CHECK(!editorview0_storage_is_valid(&short_storage), "undersized draw storage is rejected");
  CHECK(!editorview0_build_frame(&harness.state, &input, &short_storage, &frame),
        "build refuses undersized caller storage");
  input.find_open = 1;
  memset(&input.find_buffer, 0, sizeof(input.find_buffer));
  CHECK(!editorview0_build_frame(&harness.state, &input, &harness.storage, &frame),
        "open Find refuses an invalid caller buffer");
  CHECK(!editorview0_document_frame_fits(0, 0), "null document composition is rejected");
}

static void
test_deterministic_frame(void)
{
  TestHarness first_harness;
  TestHarness second_harness;
  EditorView0FrameInput first_input;
  EditorView0FrameInput second_input;
  EditorView0Frame first;
  EditorView0Frame second;
  UI0U64 first_hash;
  UI0U64 second_hash;
  harness_init(&first_harness);
  harness_init(&second_harness);
  first_input = harness_input(&first_harness, 1280, 800);
  second_input = harness_input(&second_harness, 1280, 800);
  first_input.find_open = second_input.find_open = 1;
  first_input.appearance = second_input.appearance = EditorView0Appearance_Dark;
  CHECK(editorview0_build_frame(&first_harness.state, &first_input,
                                &first_harness.storage, &first),
        "first deterministic frame builds");
  CHECK(editorview0_build_frame(&second_harness.state, &second_input,
                                &second_harness.storage, &second),
        "second deterministic frame builds");
  first_hash = frame_hash(&first);
  second_hash = frame_hash(&second);
  CHECK(first_hash == second_hash, "identical inputs produce identical layout/control/draw hash");
  printf("editorview0 frame hash: %016llx\n", (unsigned long long)first_hash);
}

#include "editorview0_document_tests.inc"

int
main(void)
{
  test_wide_light_frame();
  test_compact_find_frame();
  test_medium_toolbar_frame();
  test_semantic_appearances();
  test_pointer_and_keyboard_actions();
  test_find_focus_actions();
  test_find_text_editing();
  test_disabled_save();
  test_document_composition_contract();
  test_rich_document_projection();
  test_wrapped_active_source_projection();
  test_explicit_active_source_range();
  test_invalid_inputs_and_capacity();
  test_deterministic_frame();
  printf("editorview0 API 1: %d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
