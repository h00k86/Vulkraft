/* Table view over caller-owned rows. The caller keeps data, sort order,
 * column widths and selection; this module owns gestures, scroll and drawing.
 * Cells are requested only for the rows on screen. */
#include "ui/ui.h"
#include "ui_widget_internal.h"
#include "ui_paint_internal.h"
#include "ui_navigation_internal.h"
#include "ui_interaction_internal.h"
#include "ui_geometry_internal.h"
#include "ui_overlay_internal.h"
#include "ui_error_internal.h"
#include "ui_state_buttons_internal.h"
#include "ui_state_sliders_internal.h"
#include "ui_state_panels_internal.h"
#include "ui_state_frame_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { TEXT_SCALE = 14 };
static const float PAD = 6.0f;      /* text inset inside a cell */
static const float GRIP = 3.0f;     /* half width of a column resize grip */
static const float MARKER = 14.0f;  /* room for the sort marker */

static float column_min(const UITableColumn *c) { return c->min_width > 0 ? c->min_width : 24.0f; }

/* Quads are clipped here: backends are only required to clip text. */
static void fill(UIRect r, UIRect clip, UIColor color) {
  float x0 = fmaxf(r.x, clip.x), y0 = fmaxf(r.y, clip.y);
  float x1 = fminf(r.x + r.w, clip.x + clip.w), y1 = fminf(r.y + r.h, clip.y + clip.h);
  if (x1 > x0 && y1 > y0) ui_paint_draw_quad(x0, y0, x1 - x0, y1 - y0, color.r, color.g, color.b);
}
static UIRect intersect(UIRect a, UIRect b) {
  float x0 = fmaxf(a.x, b.x), y0 = fmaxf(a.y, b.y);
  float x1 = fminf(a.x + a.w, b.x + b.w), y1 = fminf(a.y + a.h, b.y + b.h);
  return (UIRect){x0, y0, fmaxf(0, x1 - x0), fmaxf(0, y1 - y0)};
}
static void cell_text(Font *font, const char *text, UIRect cell, UIRect clip, float reserve,
                      UITableAlign align, UIColor color) {
  UIRect visible = intersect(cell, clip);
  float room = cell.w - PAD * 2 - reserve;
  if (!text || !text[0] || room <= 0 || visible.w <= 0 || visible.h <= 0) return;
  char shown[256];
  ui_ellipsize_right(font, text, TEXT_SCALE, room, shown, sizeof(shown));
  float width = ui_paint_measure_text_width(font, shown, TEXT_SCALE);
  float x = align == UI_TABLE_ALIGN_RIGHT ? cell.x + cell.w - PAD - reserve - width : cell.x + PAD;
  if (!ui_clip_push(visible)) return;
  ui_paint_draw_text_colored(font, shown, x, cell.y + (cell.h + ui_paint_font_ascent(font, TEXT_SCALE)) * .5f,
                             TEXT_SCALE, color.r, color.g, color.b);
  ui_clip_pop();
}
/* Small triangle made of quads: no glyph dependency. Ascending points up. */
static void sort_marker(UIRect cell, UIRect clip, bool descending, UIColor color) {
  float cx = cell.x + cell.w - PAD - MARKER * .5f, top = cell.y + cell.h * .5f - 4;
  for (int k = 0; k < 4; ++k) {
    float w = 2.0f * (descending ? 4 - k : k + 1);
    fill((UIRect){cx - w * .5f, top + k * 2.0f, w, 2}, clip, color);
  }
}

static bool valid_input(const char *id, Font *font, UIRect bounds, float height,
                        const UITableColumn *columns, int column_count, int row_count,
                        UITableCellFn cell, const int *selected, const UITableSort *sort) {
  if (!ui_valid_id(id) || !font || !selected || !ui_layout_rect_valid(bounds) || bounds.h <= height ||
      !columns || column_count < 1 || column_count > UI_TABLE_MAX_COLUMNS ||
      row_count < 0 || row_count > UI_TABLE_MAX_ROWS || (row_count && !cell) ||
      (sort && (sort->column < -1 || sort->column >= column_count)))
    return false;
  for (int c = 0; c < column_count; ++c) {
    const UITableColumn *col = &columns[c];
    if (!col->label || !isfinite(col->width) || !isfinite(col->min_width) || col->min_width < 0 ||
        (col->align != UI_TABLE_ALIGN_LEFT && col->align != UI_TABLE_ALIGN_RIGHT))
      return false;
  }
  return true;
}

UITableResult ui_table(const char *id, Font *font, UIRect bounds,
                       UITableColumn *columns, int column_count,
                       int row_count, UITableCellFn cell, void *user,
                       int *selected, UITableSort *sort) {
  UITableResult result = {.activated_index = -1, .clicked_index = -1};
  UIContext *ctx = ui_overlay_context();
  UIFrameState *frame = ui_state_frame(ctx);
  UITheme theme = ui_get_theme();
  float height = isfinite(theme.row_height) && theme.row_height > 0 ? theme.row_height : 26.0f;
  if (!valid_input(id, font, bounds, height, columns, column_count, row_count, cell, selected, sort)) {
    ui_report_error(ctx, UI_ERROR_ARGUMENT, UI_OPERATION_TABLE, ui_valid_id(id) ? id : NULL);
    return result;
  }
  for (int c = 0; c < column_count; ++c)
    if (columns[c].width < column_min(&columns[c])) {
      columns[c].width = column_min(&columns[c]);
      result.column_resized = true;
    }
  if (!ui_push_id(id)) return result;
  char view_id[UI_ID_CAPACITY], scroll_id[UI_ID_CAPACITY];
  snprintf(view_id, sizeof(view_id), "%s", ui_scoped_id("view"));
  snprintf(scroll_id, sizeof(scroll_id), "%s", ui_scoped_id("scroll"));
  if (!view_id[0] || !scroll_id[0]) { ui_pop_id(); return result; }

  int old = *selected;
  if (*selected < -1 || *selected >= row_count) *selected = -1;
  UIRect header = {bounds.x, bounds.y, bounds.w, height};
  UIRect body = {bounds.x, bounds.y + height, bounds.w, bounds.h - height};
  bool allowed = ui_nav_allowed(ctx);
  bool hover = ui_pointer_hit(bounds.x, bounds.y, bounds.w, bounds.h);
  if (hover) frame->g_any_hover = true;
  ui_nav_register(ctx, view_id, bounds, UI_NAV_BUTTON, row_count > 0, hover);

  /* Keyboard: one Tab stop, selection moves like a list. */
  int page = (int)fmaxf(1, floorf(body.h / height) - 1);
  bool keyboard = false;
  size_t event_count; InputKeyEvent *events = ui_frame_events(&event_count);
  for (size_t n = 0; n < event_count && row_count > 0; ++n) {
    InputKeyEvent *event = &events[n];
    if (event->consumed || event->kind != INPUT_KEY ||
        (event->action != PLATFORM_PRESS && event->action != PLATFORM_REPEAT)) continue;
    int key = event->key;
    bool activate = key == PLATFORM_KEY_ENTER || key == PLATFORM_KEY_KP_ENTER || key == PLATFORM_KEY_SPACE;
    bool recognized = activate || key == PLATFORM_KEY_UP || key == PLATFORM_KEY_DOWN ||
      key == PLATFORM_KEY_PAGE_UP || key == PLATFORM_KEY_PAGE_DOWN ||
      key == PLATFORM_KEY_HOME || key == PLATFORM_KEY_END;
    if (!recognized || !ui_nav_key(ctx, view_id, key, !activate)) continue;
    if (activate) { if (*selected >= 0) result.activated_index = *selected; continue; }
    keyboard = true;
    int s = *selected;
    if (key == PLATFORM_KEY_HOME) s = 0;
    else if (key == PLATFORM_KEY_END) s = row_count - 1;
    else if (s < 0) s = 0;
    else if (key == PLATFORM_KEY_UP) s -= 1;
    else if (key == PLATFORM_KEY_DOWN) s += 1;
    else if (key == PLATFORM_KEY_PAGE_UP) s -= page;
    else s += page;
    *selected = s < 0 ? 0 : s >= row_count ? row_count - 1 : s;
  }

  /* Header gestures run before the scroll scope: its input clip would hide them. */
  float left[UI_TABLE_MAX_COLUMNS + 1];
  left[0] = bounds.x;
  for (int c = 0; c < column_count; ++c) left[c + 1] = left[c] + columns[c].width;
  int grip_hover = -1; bool resizing = false;
  for (int c = 0; c < column_count; ++c) {
    char grip_id[32]; snprintf(grip_id, sizeof(grip_id), "w%d", c);
    UISliderState *grip = ui_slider_state(ui_scoped_id(grip_id));
    if (!grip) continue;
    float edge = left[c] + columns[c].width;
    UIRect zone = intersect((UIRect){edge - GRIP, header.y, GRIP * 2, header.h}, header);
    bool over = grip_hover < 0 && allowed && ui_pointer_hit(zone.x, zone.y, zone.w, zone.h);
    if (over) grip_hover = c;
    if (ui_pointer_drag(&grip->dragging, over, true)) grip->grab_offset = frame->g_mouse_x - edge;
    if (grip->dragging) {
      resizing = true;
      float width = fmaxf(column_min(&columns[c]), frame->g_mouse_x - grip->grab_offset - left[c]);
      if (width != columns[c].width) { columns[c].width = width; result.column_resized = true; }
    }
  }
  for (int c = 0; c < column_count; ++c) left[c + 1] = left[c] + columns[c].width;
  for (int c = 0; c < column_count && sort; ++c) {
    if (!columns[c].sortable || left[c] >= header.x + header.w) continue;
    float right = c == column_count - 1 ? fmaxf(left[c + 1], header.x + header.w) : left[c + 1];
    UIRect head = intersect((UIRect){left[c], header.y, right - left[c], header.h}, header);
    char head_id[32]; snprintf(head_id, sizeof(head_id), "h%d", c);
    UIState *state = ui_button_state(ui_scoped_id(head_id));
    bool over = grip_hover < 0 && !resizing && allowed && ui_pointer_hit(head.x, head.y, head.w, head.h);
    if (state && ui_pointer_activate(&state->is_pressed, over, true)) {
      if (sort->column == c) sort->descending = !sort->descending;
      else { sort->column = c; sort->descending = false; }
      result.sort_changed = true;
    }
  }

  /* Prime content metrics before begin so the first frame's wheel, scrollbar
   * and keyboard reveal use this frame's row count. */
  float content = (float)row_count * height;
  UIPanelsState *panels = ui_state_panels(ctx);
  for (int i = 0; i < panels->g_scroll_state_count; ++i)
    if (!strcmp(panels->g_scroll_states[i].id, scroll_id)) panels->g_scroll_states[i].content_height = content;
  UIScrollScope scroll = ui_scroll_begin("scroll", body, 1);
  if (scroll.state_index >= 0) {
    UIScrollState *s = &panels->g_scroll_states[scroll.state_index];
    s->content_height = content;
    if (keyboard && *selected >= 0) {
      float top = *selected * height;
      if (top < s->offset) s->offset = top;
      if (top + height > s->offset + body.h) s->offset = top + height - body.h;
    }
    s->offset = fmaxf(0, fminf(fmaxf(0, content - body.h), s->offset));
    scroll.offset = s->offset;
  }
  float view_w = fminf(body.w, scroll.layout.bounds.w);
  UIRect view = {body.x, body.y, view_w, body.h};
  float last_right = fmaxf(left[column_count], bounds.x + view_w);

  if (scroll.clip_pushed && row_count > 0) {
    int first = (int)floorf(scroll.offset / height), last = (int)floorf((scroll.offset + body.h) / height);
    if (first < 0) first = 0;
    if (last > row_count - 1) last = row_count - 1;
    for (int i = first; i <= last; ++i) {
      UIRect r = {view.x, body.y + i * height - scroll.offset, view_w, height};
      char row_id[32]; snprintf(row_id, sizeof(row_id), "r%d", i);
      UIState *state = ui_button_state(ui_scoped_id(row_id));
      bool over = allowed && !resizing && ui_pointer_hit(r.x, r.y, r.w, r.h);
      if (state && ui_pointer_activate(&state->is_pressed, over, true)) {
        *selected = i; result.clicked_index = i;
      }
      UIColor bg = i == *selected ? theme.selected : over ? theme.button_hover :
                   (i & 1) ? theme.field : theme.panel;
      fill(r, view, bg);
      for (int c = 0; c < column_count && left[c] < view.x + view.w; ++c) {
        float right = c == column_count - 1 ? last_right : left[c + 1];
        char scratch[256] = "";
        const char *text = cell(user, i, c, scratch, sizeof(scratch));
        cell_text(font, text, (UIRect){left[c], r.y, right - left[c], height}, view, 0,
                  columns[c].align, theme.text);
      }
    }
  }
  scroll.layout.cursor_y = body.y + content - scroll.offset;
  ui_scroll_end(&scroll);

  /* Header and column separators on top of the rows. */
  fill(header, bounds, theme.panel_header);
  for (int c = 0; c < column_count && left[c] < header.x + header.w; ++c) {
    float right = c == column_count - 1 ? fmaxf(left[c + 1], header.x + header.w) : left[c + 1];
    UIRect head = {left[c], header.y, right - left[c], header.h};
    bool sorted = sort && sort->column == c;
    cell_text(font, columns[c].label, head, header, sorted ? MARKER : 0, columns[c].align, theme.text);
    if (sorted) sort_marker(head, header, sort->descending, theme.accent);
    if (c < column_count - 1) {
      UIColor line = grip_hover == c ? theme.accent : theme.border;
      fill((UIRect){left[c + 1] - 1, header.y, 1, header.h}, header, line);
      fill((UIRect){left[c + 1] - 1, body.y, 1, fminf(body.h, content)}, view, theme.border);
    }
  }
  fill((UIRect){header.x, header.y + header.h - 1, header.w, 1}, bounds, theme.border);
  ui_nav_ring(view_id, bounds);
  ui_pop_id();
  result.selection_changed = old != *selected;
  return result;
}
