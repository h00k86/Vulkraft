/* Esempio 4: layout a righe, sezioni richiudibili e area scorrevole.
 *
 *   make examples && ./build/example-layout_scroll.out
 *
 * Il layout non disegna: restituisce la quota della prossima riga. Un'area
 * scorrevole misura da sola l'altezza del contenuto; le sezioni si aprono e
 * chiudono cliccando sull'intestazione e ricordano lo stato. */
#include "app/application.h"
#include "render/text_renderer.h"
#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>

#define ITEM_COUNT 40

typedef struct {
  bool done[ITEM_COUNT];
} Checklist;

static void draw(APP *app, void *user_data) {
  Checklist *list = user_data;
  Font *font = &app->renderer.font;
  UITheme theme = ui_get_theme();
  draw_quad(app, 0, 0, VIRTUAL_W, VIRTUAL_H, theme.editor_background.r,
            theme.editor_background.g, theme.editor_background.b);

  UIPanel panel = ui_panel_begin("tasks", "Attività", font,
                                 (UIRect){20, 20, 460, VIRTUAL_H - 40}, 1);
  if (panel.clip_pushed) {
    /* Riga con tre pulsanti di uguale larghezza. */
    UIRow row = ui_row_begin(&panel.layout, 3);
    const char *labels[3] = {"Tutte", "Nessuna", "Inverti"};
    for (int i = 0; i < 3; ++i) {
      UIRect cell = ui_row_next(&row);
      UIButtonStyle style = {.min_width = cell.w, .max_width = cell.w, .min_height = cell.h};
      char id[32];
      snprintf(id, sizeof id, "tasks/action%d", i);
      if (ui_button_labeled(id, labels[i], font, ANCHOR_TOP_LEFT, 0, 14, cell.x, cell.y, &style))
        for (int k = 0; k < ITEM_COUNT; ++k)
          list->done[k] = i == 0 ? true : i == 1 ? false : !list->done[k];
    }
    ui_layout_space(&panel.layout, 8);

    /* L'area scorrevole occupa lo spazio rimasto nel pannello. */
    float top = panel.layout.cursor_y;
    UIRect viewport = {panel.content.x, top, panel.content.w,
                       panel.content.y + panel.content.h - top};
    UIScrollScope scroll = ui_scroll_begin("tasks/scroll", viewport, 1);
    if (scroll.clip_pushed) {
      for (int group = 0; group < 4; ++group) {
        char id[32], title[32];
        snprintf(id, sizeof id, "group%d", group);
        snprintf(title, sizeof title, "Gruppo %d", group + 1);
        UISection section = ui_section_begin(&scroll.layout, id, title, font);
        if (section.open) {
          for (int i = group * 10; i < group * 10 + 10; ++i) {
            float y = ui_layout_next_row(&section.layout);
            char item_id[32], label[32];
            snprintf(item_id, sizeof item_id, "item%d", i);
            snprintf(label, sizeof label, "Attività %d", i + 1);
            ui_checkbox(ui_scoped_id(item_id), label, font,
                        section.layout.bounds.x + section.layout.indent, y, 14, &list->done[i]);
          }
        }
        ui_section_end(&section);
      }
    }
    ui_scroll_end(&scroll);
  }
  ui_panel_end(&panel);
}

int main(void) {
  APP app = {0};
  Checklist list = {0};
  app.title = "Esempio: layout e scorrimento";
  app.settings.video.width = 520;
  app.settings.video.height = 600;
  if (!app_init(&app)) {
    fprintf(stderr, "Avvio fallito: %s\n", app.error.stage ? app.error.stage : "?");
    app_shutdown(&app);
    return EXIT_FAILURE;
  }
  const AppCallbacks callbacks = {.draw = draw};
  app_run(&app, &callbacks, &list);
  int result = app.error.code ? EXIT_FAILURE : EXIT_SUCCESS;
  app_shutdown(&app);
  return result;
}
