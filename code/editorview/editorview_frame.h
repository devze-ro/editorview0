#ifndef EDITORVIEW_FRAME_H
#define EDITORVIEW_FRAME_H

#include "editor0.h"
#include "ui0.h"

#if EDITOR0_API_VERSION != 1
#  error "EditorView0 requires Editor0 API 1"
#endif
#if UI0_API_VERSION != 91
#  error "EditorView0 requires UI0 API 91"
#endif

enum
{
  EDITORVIEW0_MIN_LAYOUT_BOXES = 32,
  EDITORVIEW0_MIN_SIGNAL_RECORDS = 24,
  EDITORVIEW0_MIN_CONTROL_RECORDS = 32,
  EDITORVIEW0_MIN_TEXT_INPUT_RECORDS = 2,
  EDITORVIEW0_MIN_DRAW_COMMANDS = 192,
  EDITORVIEW0_MIN_LABEL_RECORDS = 32,
};

typedef enum EditorView0Appearance
{
  EditorView0Appearance_Light,
  EditorView0Appearance_Dark,
  EditorView0Appearance_HighContrast,
} EditorView0Appearance;

typedef UI0U32 EditorView0ActionFlags;
enum
{
  EditorView0Action_None          = 0,
  EditorView0Action_Save          = (1u << 0),
  EditorView0Action_Undo          = (1u << 1),
  EditorView0Action_Redo          = (1u << 2),
  EditorView0Action_Bold          = (1u << 3),
  EditorView0Action_Italic        = (1u << 4),
  EditorView0Action_Link          = (1u << 5),
  EditorView0Action_Heading       = (1u << 6),
  EditorView0Action_OpenFind      = (1u << 7),
  EditorView0Action_FindPrevious  = (1u << 8),
  EditorView0Action_FindNext      = (1u << 9),
  EditorView0Action_ReplaceOne    = (1u << 10),
  EditorView0Action_ReplaceAll    = (1u << 11),
  EditorView0Action_CloseFind     = (1u << 12),
  EditorView0Action_FindEdited    = (1u << 13),
  EditorView0Action_ReplaceEdited = (1u << 14),
  EditorView0Action_FindCommitted = (1u << 15),
  EditorView0Action_Media         = (1u << 16),
  EditorView0Action_InlineCode    = (1u << 17),
  EditorView0Action_InlineMenu    = (1u << 18),
  EditorView0Action_BlockMenu     = (1u << 19),
  EditorView0Action_TableMenu     = (1u << 20),
  EditorView0Action_FocusFind     = (1u << 21),
  EditorView0Action_FocusReplace  = (1u << 22),
};

typedef UI0U32 EditorView0ErrorFlags;
enum
{
  EditorView0Error_None       = 0,
  EditorView0Error_BadInput   = (1u << 0),
  EditorView0Error_Capacity   = (1u << 1),
  EditorView0Error_Layout     = (1u << 2),
  EditorView0Error_Signal     = (1u << 3),
  EditorView0Error_Control    = (1u << 4),
  EditorView0Error_TextInput  = (1u << 5),
  EditorView0Error_Draw       = (1u << 6),
};

typedef struct EditorView0State
{
  UI0SignalContext signals;
  UI0TextInputState find_text_state;
  UI0TextInputState replace_text_state;
  UI0B32 initialized;
} EditorView0State;

typedef struct EditorView0LabelRecord
{
  UI0ID id;
  const char *text;
  UI0S32 text_length;
} EditorView0LabelRecord;

typedef struct EditorView0Storage
{
  UI0LayoutBox *layout_boxes;
  UI0S32 layout_box_capacity;
  UI0SignalRecord *signal_records;
  UI0S32 signal_record_capacity;
  UI0ControlRecord *control_records;
  UI0S32 control_record_capacity;
  UI0TextInputRecord *text_input_records;
  UI0S32 text_input_record_capacity;
  UI0DrawCommand *draw_commands;
  UI0S32 draw_command_capacity;
  EditorView0LabelRecord *label_records;
  UI0S32 label_record_capacity;
} EditorView0Storage;

typedef struct EditorView0FrameInput
{
  UI0U64 frame_index;
  UI0Rect viewport;
  UI0InputState input;
  EditorView0Appearance appearance;
  const char *title;
  const char *subtitle;
  const char *status;
  const char *mode_label;
  UI0B32 dirty;
  UI0B32 read_only;
  UI0B32 can_save;
  UI0B32 can_undo;
  UI0B32 can_redo;
  UI0B32 bold_selected;
  UI0B32 italic_selected;
  UI0B32 heading_selected;
  UI0B32 inline_code_selected;
  UI0B32 find_open;
  UI0B32 can_find_previous;
  UI0B32 can_find_next;
  UI0B32 can_replace;
  UI0B32 can_replace_all;
  UI0B32 find_busy;
  UI0TextInputBuffer find_buffer;
  UI0TextInputBuffer replace_buffer;
  UI0TextInputFrameInput find_input;
  UI0TextInputFrameInput replace_input;
} EditorView0FrameInput;

typedef struct EditorView0Frame
{
  UI0B32 valid;
  UI0B32 compact;
  UI0B32 minimal_toolbar;
  EditorView0ActionFlags actions;
  EditorView0ErrorFlags error_flags;
  UI0Rect viewport;
  UI0Rect header_rect;
  UI0Rect toolbar_rect;
  UI0Rect find_rect;
  UI0Rect document_rect;
  UI0Rect status_rect;
  UI0ResolvedTheme resolved_theme;
  UI0DrawTheme draw_theme;
  UI0LayoutContext layout;
  UI0ControlContext controls;
  UI0TextInputContext text_inputs;
  UI0DrawContext draw;
  EditorView0LabelRecord *labels;
  UI0S32 label_count;
} EditorView0Frame;

void editorview0_state_init(EditorView0State *state);
UI0B32 editorview0_storage_is_valid(const EditorView0Storage *storage);
EditorView0FrameInput editorview0_frame_input_defaults(UI0Rect viewport);
UI0B32 editorview0_build_frame(EditorView0State *state,
                               const EditorView0FrameInput *input,
                               const EditorView0Storage *storage,
                               EditorView0Frame *out_frame);
UI0B32 editorview0_action_has(const EditorView0Frame *frame,
                              EditorView0ActionFlags action);
const EditorView0LabelRecord *editorview0_label_for_id(const EditorView0Frame *frame,
                                                       UI0ID id);
const UI0ControlRecord *editorview0_control_for_id(const EditorView0Frame *frame,
                                                   UI0ID id);
const UI0TextInputRecord *editorview0_text_input_for_id(const EditorView0Frame *frame,
                                                        UI0ID id);
PresentationEngineRect editorview0_document_viewport(const EditorView0Frame *frame);
UI0B32 editorview0_document_frame_fits(const EditorView0Frame *view,
                                       const EditorHeadlessUiFrame *document);

#endif /* EDITORVIEW_FRAME_H */
