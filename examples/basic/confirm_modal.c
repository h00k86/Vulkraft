/* Esempio 5: finestra modale di conferma, anche alla chiusura dell'app.
 *
 *   make examples && ./build/example-confirm_modal.out
 *
 * La modale blocca l'input dei widget dietro di lei. Lo stato "aperta" è una
 * bool dell'applicazione: un pulsante la mette a true, la X o i pulsanti della
 * modale a false. La stessa modale chiede conferma quando l'utente chiude la
 * finestra: close_requested rimanda la chiusura finché non si conferma. */
#include "app/application.h"
#include "render/text_renderer.h"
#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>

typedef enum { ASK_DELETE, ASK_QUIT } Question;

typedef struct {
  bool modal_open;
  Question question;   /* cosa chiede la modale */
  bool quit_confirmed; /* l'utente ha scelto "Esci" */
  int deleted;
} State;

static void draw(APP *app, void *user_data) {
  State *s = user_data;
  Font *font = &app->renderer.font;
  UITheme theme = ui_get_theme();
  draw_quad(app, 0, 0, VIRTUAL_W, VIRTUAL_H, theme.editor_background.r,
            theme.editor_background.g, theme.editor_background.b);

  char text[64];
  snprintf(text, sizeof text, "File eliminati: %d", s->deleted);
  draw_text_colored(app, font, text, 40, 60, 20, theme.text.r, theme.text.g, theme.text.b);
  UIButtonStyle danger = {.min_width = 160, .min_height = 34, .danger = true};
  if (ui_button_labeled("delete", "Elimina file...", font, ANCHOR_TOP_LEFT, 0, 16, 40, 90, &danger)) {
    s->question = ASK_DELETE;
    s->modal_open = true;
  }
  draw_text_colored(app, font, "Chiudi la finestra per vedere la conferma di uscita.",
                    40, 170, 14, theme.text_muted.r, theme.text_muted.g, theme.text_muted.b);

  /* La modale si disegna dopo il resto, così sta sopra. x, y, w, h ricevono
   * l'area del contenuto. */
  bool quit = s->question == ASK_QUIT;
  float x, y, w, h;
  if (ui_modal_begin("confirm", quit ? "Uscire?" : "Conferma", font, 380, 170,
                     &s->modal_open, &x, &y, &w, &h)) {
    draw_text_colored(app, font, quit ? "Chiudere l'applicazione?" : "Eliminare il file?",
                      x, y + 24, 16, theme.text.r, theme.text.g, theme.text.b);
    UIButtonStyle yes = {.min_width = 110, .min_height = 32, .danger = true};
    UIButtonStyle no = {.min_width = 110, .min_height = 32};
    float buttons_y = y + h - 32;
    if (ui_button_labeled("confirm/yes", quit ? "Esci" : "Elimina", font,
                          ANCHOR_TOP_LEFT, 0, 15, x + w - 230, buttons_y, &yes)) {
      if (quit) {
        s->quit_confirmed = true;
        app_request_close(app); /* ora close_requested accetta */
      } else {
        s->deleted++;
      }
      s->modal_open = false;
    }
    if (ui_button_labeled("confirm/no", "Annulla", font, ANCHOR_TOP_LEFT, 0, 15,
                          x + w - 110, buttons_y, &no))
      s->modal_open = false;
  }
  ui_modal_end("confirm", s->modal_open); /* sempre, anche se chiusa */
}

/* Chiamata quando l'utente chiude la finestra o dopo app_request_close(). */
static bool close_requested(APP *app, void *user_data) {
  (void)app;
  State *s = user_data;
  if (s->quit_confirmed) return true;
  s->question = ASK_QUIT;
  s->modal_open = true;
  return false; /* rimanda la chiusura e mostra la modale */
}

int main(void) {
  APP app = {0};
  State state = {0};
  app.title = "Esempio: modale di conferma";
  app.settings.video.width = 700;
  app.settings.video.height = 400;
  if (!app_init(&app)) {
    fprintf(stderr, "Avvio fallito: %s\n", app.error.stage ? app.error.stage : "?");
    app_shutdown(&app);
    return EXIT_FAILURE;
  }
  const AppCallbacks callbacks = {.draw = draw, .close_requested = close_requested};
  app_run(&app, &callbacks, &state);
  int result = app.error.code ? EXIT_FAILURE : EXIT_SUCCESS;
  app_shutdown(&app);
  return result;
}
