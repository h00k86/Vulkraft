/* Esempio 1: inizializza GraphicsApp, apre una finestra e disegna un box.
 *
 *   make examples && ./build/example-hello_box.out
 *
 * Struttura di ogni programma GraphicsApp:
 *   1. APP azzerata, con titolo e dimensioni della finestra;
 *   2. app_init(): finestra, Vulkan, font e contesto UI;
 *   3. app_run(): chiama draw() a ogni frame finché la finestra si chiude;
 *   4. app_shutdown(): libera tutto, anche dopo un errore. */
#include "app/application.h"
#include "render/text_renderer.h"
#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>

/* Chiamata a ogni frame. La UI è già aperta: si disegna e basta. */
static void draw(APP *app, void *user_data) {
  (void)user_data;
  Font *font = &app->renderer.font;
  UITheme theme = ui_get_theme();

  /* Sfondo: un rettangolo grande quanto il canvas. */
  draw_quad(app, 0, 0, VIRTUAL_W, VIRTUAL_H, theme.editor_background.r,
            theme.editor_background.g, theme.editor_background.b);

  /* Un box (pannello con titolo) centrato nella finestra. */
  UIRect bounds = {(VIRTUAL_W - 360) * 0.5f, (VIRTUAL_H - 140) * 0.5f, 360, 140};
  UIPanel box = ui_panel_begin("hello/box", "Il mio primo box", font, bounds, 1);
  if (box.clip_pushed) {
    /* Il layout del pannello restituisce la quota di ogni riga. */
    float y = ui_layout_next_row(&box.layout);
    /* draw_text_colored vuole la linea di base, non il bordo superiore. */
    draw_text_colored(app, font, "Ciao! Questa è una finestra GraphicsApp.",
                      box.content.x, y + box.layout.row_height * 0.7f, 16,
                      theme.text.r, theme.text.g, theme.text.b);
    ui_layout_space(&box.layout, 12);
    y = ui_layout_next_row(&box.layout);
    UIButtonStyle style = {.min_width = 120, .min_height = 32};
    if (ui_button_labeled("hello/quit", "Esci", font, ANCHOR_TOP_LEFT, 0, 16,
                          box.content.x, y, &style))
      app_request_close(app); /* chiude dopo questo frame */
  }
  ui_panel_end(&box);
}

int main(void) {
  APP app = {0};
  app.title = "Esempio: finestra e box";
  app.settings.video.width = 800;
  app.settings.video.height = 500;

  if (!app_init(&app)) {
    fprintf(stderr, "Avvio fallito: %s\n", app.error.stage ? app.error.stage : "?");
    app_shutdown(&app);
    return EXIT_FAILURE;
  }
  const AppCallbacks callbacks = {.draw = draw};
  app_run(&app, &callbacks, NULL);

  int result = app.error.code ? EXIT_FAILURE : EXIT_SUCCESS;
  if (result != EXIT_SUCCESS)
    fprintf(stderr, "Errore: %s\n", app.error.stage ? app.error.stage : "?");
  app_shutdown(&app);
  return result;
}
