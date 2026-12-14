/* Esempio 2: pulsanti e stato dell'applicazione.
 *
 *   make examples && ./build/example-button_counter.out
 *
 * Lo stato (il contatore) appartiene all'applicazione e arriva a draw()
 * attraverso user_data. Un pulsante restituisce true solo nel frame in cui
 * viene premuto (clic, oppure Invio/Spazio con il focus da tastiera: Tab). */
#include "app/application.h"
#include "render/text_renderer.h"
#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  int count;
} Counter;

static void draw(APP *app, void *user_data) {
  Counter *counter = user_data;
  Font *font = &app->renderer.font;
  UITheme theme = ui_get_theme();
  draw_quad(app, 0, 0, VIRTUAL_W, VIRTUAL_H, theme.editor_background.r,
            theme.editor_background.g, theme.editor_background.b);

  char text[64];
  snprintf(text, sizeof text, "Hai premuto %d volte", counter->count);
  draw_text_colored(app, font, text, 40, 70, 28, theme.text.r, theme.text.g, theme.text.b);

  /* Tre pulsanti affiancati: id stabile, testo libero, posizione assoluta. */
  UIButtonStyle style = {.min_width = 120, .min_height = 36};
  if (ui_button_labeled("counter/add", "+1", font, ANCHOR_TOP_LEFT, 0, 18, 40, 100, &style))
    counter->count++;
  if (ui_button_labeled("counter/sub", "-1", font, ANCHOR_TOP_LEFT, 0, 18, 170, 100, &style))
    counter->count--;
  UIButtonStyle reset = style;
  reset.danger = true;               /* colori da azione distruttiva */
  reset.disabled = counter->count == 0;
  if (ui_button_labeled("counter/reset", "Azzera", font, ANCHOR_TOP_LEFT, 0, 18, 300, 100, &reset))
    counter->count = 0;

  /* Un pulsante ancorato all'angolo in basso a destra, a 20 px dai bordi. */
  if (ui_button_labeled("counter/quit", "Esci", font, ANCHOR_BOTTOM_RIGHT, 20, 16, 0, 0, NULL))
    app_request_close(app);
}

int main(void) {
  APP app = {0};
  Counter counter = {0};
  app.title = "Esempio: pulsanti";
  if (!app_init(&app)) {
    fprintf(stderr, "Avvio fallito: %s\n", app.error.stage ? app.error.stage : "?");
    app_shutdown(&app);
    return EXIT_FAILURE;
  }
  const AppCallbacks callbacks = {.draw = draw};
  app_run(&app, &callbacks, &counter);
  int result = app.error.code ? EXIT_FAILURE : EXIT_SUCCESS;
  app_shutdown(&app);
  return result;
}
