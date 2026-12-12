/* SPDX-License-Identifier: Apache-2.0 */
#include "src/main.c"
#include <assert.h>
#include <string.h>
static uint8_t saved[512];
static uint32_t length, rows;
static int fail;
static int32_t load(uint32_t o, uint8_t *out, uint32_t n) {
  assert(o == 7);
  if (!length)
    return -2;
  if (length > n)
    return -28;
  memcpy(out, saved, length);
  return length;
}
static int32_t save(uint32_t o, const uint8_t *in, uint32_t n) {
  assert(o == 7 && n <= 512);
  if (fail)
    return -5;
  memcpy(saved, in, n);
  length = n;
  return 0;
}
static void redraw(uint32_t o) { assert(o == 7); }
static int32_t layout(uint32_t o, int32_t x, uint32_t y) {
  assert(o == 7 && x == 12 && y == 9);
  return 0;
}
static uint32_t row(uint32_t p, const char *t, const char *v, uint32_t a,
                    uint32_t f) {
  (void)p;
  (void)t;
  (void)v;
  (void)a;
  (void)f;
  return ++rows;
}
static cube_radio_host_v1 h;
static cube_preference_ui_v1 ui;
static cube_ui_v1 *view;
static cube_host_v1 *setup(void) {
  cube_settings_host_v1 *s = &h.base.input.terminal.settings;
  s->read_config = load;
  s->write_config = save;
  cube_host_v1 *b = &s->display.calendar.host;
  b->owner = 7;
  b->abi = 1;
  b->redraw = redraw;
  assert(cube_plugin.activate(b) < 0);
  b->size = sizeof(h);
  cube_page_layout_ui_v1 *l =
      &ui.candidates.navigation.list.controls.input.chinese.keyboard.layout;
  l->configure_page = layout;
  view = &l->file.file.directory.ui;
  view->size = sizeof(ui);
  view->owner = 7;
  view->abi = 1;
  view->row = row;
  return b;
}
static char name[32];
static int32_t get(uint32_t o, uint8_t *b, uint32_t n) {
  assert(o == 7 && n >= 32);
  memcpy(b, name, 32);
  return strlen(name);
}
static int32_t rename_name(uint32_t o, const uint8_t *b, uint32_t n) {
  assert(o == 7 && n <= 31);
  if (n)
    memcpy(name, b, n);
  name[n] = 0;
  return 0;
}
static int32_t input(uint32_t o, uint8_t *b, uint32_t n, uint32_t *s) {
  assert(o == 7 && n >= 6);
  *s = 2;
  memcpy(b, "手环", 6);
  return 6;
}
static int32_t edit(uint32_t o, const uint8_t *b, uint32_t n, uint32_t a) {
  assert(o == 7 && b && n == 0 && a == 4);
  return 0;
}
int main(void) {
  cube_host_v1 *b = setup();
  h.local_name = get;
  h.rename_local = rename_name;
  b->read_input = input;
  h.base.input.terminal.settings.request_text = edit;
  assert(!valid((const uint8_t *)"\xed\xa0\x80", 3) &&
         !valid((const uint8_t *)"\xe4", 1));
  assert(!valid((const uint8_t *)"01234567890123456789012345678901", 32));
  assert(!activate(b) && !render(0, view) && rows == 4);
  assert(!event(0, 1) && !event(0, 4) && !strcmp(name, "手环"));
  assert(!event(0, 1) && !*name && record[1] == 6);
  assert(!event(0, 1) && !strcmp(name, "手环"));
  fail = 1;
  assert(!event(0, 3) && error && !strcmp(name, "手环"));
  fail = 0;
  assert(!rename_name(7, NULL, 0)); // Core release before module deactivation.
  assert(!deactivate() && !*name && !activate(b) && !strcmp(name, "手环"));
  assert(!event(0, 3) && !*name && !record[1] && length == 2);
}
