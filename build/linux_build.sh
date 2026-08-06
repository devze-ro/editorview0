#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
EDITOR0_DIR=${EDITORVIEW0_EDITOR0_DIR:-"$ROOT/../editor0-ecr15b-physical-extraction"}
UI0_DIR=${EDITORVIEW0_UI0_DIR:-"$ROOT/../ui0"}
GROUND0_DIR=${EDITORVIEW0_GROUND0_DIR:-"$ROOT/../ground0-os-file-publish-no-replace-product-snapshot"}
OUT_DIR="$ROOT/build/linux"

test -f "$EDITOR0_DIR/code/editor0.h"
test -f "$UI0_DIR/code/ui0.h"
test -f "$GROUND0_DIR/code/base/base_unicode.c"
mkdir -p "$OUT_DIR"

cc -std=c11 -Wall -Wextra -Werror -O0 -g \
  -I "$ROOT/code" \
  -I "$EDITOR0_DIR/code" \
  -I "$UI0_DIR/code" \
  -I "$GROUND0_DIR/code" \
  "$GROUND0_DIR/code/base/base_unicode.c" \
  "$GROUND0_DIR/code/base/base_text_edit.c" \
  "$GROUND0_DIR/code/base/base_text_history.c" \
  "$UI0_DIR/code/ui0.c" \
  "$ROOT/code/editorview0.c" \
  "$ROOT/code/tests/editorview0_tests_main.c" \
  -o "$OUT_DIR/editorview0_tests"

if [ "${1:-}" != "no_run" ]; then
  "$OUT_DIR/editorview0_tests"
fi

