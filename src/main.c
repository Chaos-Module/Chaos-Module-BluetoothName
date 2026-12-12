/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
static const cube_radio_host_v1 *api;
static const cube_host_v1 *host;
static int error;
#define config (api->base.input.terminal.settings)
static void status_row(const cube_ui_v1 *ui) {
  if (error)
    ui->row(ui->parent, "操作失败", "请检查设置后重试", 0, CUBE_ROW_INFO);
}
static uint8_t record[33];
static int valid(const uint8_t *s, unsigned n) {
  if (!n || n > 31)
    return 0;
  for (unsigned i = 0; i < n;) {
    unsigned c = s[i++];
    if (c < 32 || c == 127)
      return 0;
    if (c < 128)
      continue;
    if (c < 194 || c > 244)
      return 0;
    unsigned tails = c < 224 ? 1 : c < 240 ? 2 : 3;
    if (n - i < tails || (c == 224 && s[i] < 160) ||
        (c == 237 && s[i] >= 160) || (c == 240 && s[i] < 144) ||
        (c == 244 && s[i] >= 144) || (c == 194 && s[i] < 160))
      return 0;
    while (tails--)
      if ((s[i++] & 192) != 128)
        return 0;
  }
  return 1;
}
static int apply(const uint8_t *r) {
  return api->rename_local(host->owner, r[0] ? r + 2 : NULL, r[0] ? r[1] : 0);
}
static int32_t activate(const cube_host_v1 *h) {
  if (!h || h->size < sizeof(*api) || h->abi != 1 || !h->redraw)
    return -71;
  api = (const void *)h;
  if (!config.read_config || !config.write_config || !api->local_name ||
      !api->rename_local || !config.request_text || !h->read_input)
    return -71;
  int n = config.read_config(h->owner, record, sizeof record);
  if (n == -2)
    record[0] = record[1] = 0;
  else if (n < 2 || n != record[1] + 2 || record[0] > 1 ||
           ((record[1] || record[0]) && !valid(record + 2, record[1])))
    return -22;
  host = h;
  error = 0;
  if (record[0])
    error = apply(record);
  return 0;
}
static int32_t deactivate(void) {
  // Core has already quiesced the worker and restored the radio lease.
  host = NULL;
  return 0;
}
static const char *title(uint32_t p) { return p ? NULL : "设备蓝牙名称"; }
static int32_t render(uint32_t p, const cube_ui_v1 *u) {
  if (!host || p || !u || u->abi != 1 ||
      u->size < sizeof(cube_preference_ui_v1) || u->owner != host->owner ||
      !u->row)
    return -22;
  const cube_page_layout_ui_v1 *layout = (const void *)u;
  if (!layout->configure_page || layout->configure_page(u->owner, 12, 9))
    return -22;
  uint8_t name[65];
  int n = api->local_name(host->owner, name, 64);
  if (n > 0 && n <= 64)
    name[n] = 0;
  u->row(u->parent, "自定义名称", NULL, 1,
         CUBE_ROW_SWITCH | CUBE_ROW_AFTER(6) |
             (record[0] ? CUBE_ROW_CHECKED : 0));
  u->row(u->parent, "当前蓝牙名称",
         n > 0 && n <= 64 ? (char *)name
         : n == -11       ? "处理中"
                          : "读取失败，点击重试",
         5, CUBE_ROW_LINK | CUBE_ROW_AFTER(6));
  u->row(u->parent, "设置自定义名称", NULL, 2,
         CUBE_ROW_LINK | CUBE_ROW_AFTER(6));
  u->row(u->parent, "恢复设备名称", NULL, 3, CUBE_ROW_LINK);
  if (error == -22)
    u->row(u->parent, "名称无效", "请输入1至31字节", 0, CUBE_ROW_INFO);
  else
    status_row(u);
  return 0;
}
static int32_t event(uint32_t p, uint32_t a) {
  if (!host || p || a < 1 || a > 5)
    return -22;
  if (a == 5) {
    error = apply(record);
    host->redraw(host->owner);
    return 0;
  }
  if (a == 2 || (a == 1 && !record[1]))
    return config.request_text(host->owner, record + 2, record[1], 4);
  uint8_t next[33];
  for (int i = 0; i < 33; i++)
    next[i] = record[i];
  if (a == 1)
    next[0] ^= 1;
  if (a == 3)
    next[0] = next[1] = 0;
  if (a == 4) {
    uint8_t text[513];
    uint32_t state = 0;
    int n = host->read_input(host->owner, text, sizeof text, &state);
    if (state == CUBE_INPUT_CANCELLED)
      return 0;
    if (state != CUBE_INPUT_ACCEPTED || n < 1 || !valid(text, n)) {
      error = -22;
      host->redraw(host->owner);
      return 0;
    }
    next[0] = 1;
    next[1] = n;
    for (int i = 0; i < n; i++)
      next[i + 2] = text[i];
  }
  // Persist desired state first. A failed write must never start a radio job.
  // A queued request is confirmed separately by the current-name readback.
  error = config.write_config(host->owner, next, 2 + next[1]);
  if (!error) {
    error = apply(next);
    if (error) {
      if (config.write_config(host->owner, record, 2 + record[1]) != 0)
        error = -5;
    } else {
      for (int i = 0; i < 33; i++)
        record[i] = next[i];
    }
  }
  host->redraw(host->owner);
  return 0;
}
const cube_plugin_v1 cube_plugin = {sizeof(cube_plugin_v1),
                                    CUBE_DESCRIPTOR_MAGIC,
                                    1,
                                    "bluetooth_name",
                                    1,
                                    activate,
                                    deactivate,
                                    title,
                                    render,
                                    event};
