/* Esempio 3: un pannello di proprietà.
 *
 *   make examples && ./build/example-property_panel.out
 *
 * Le righe ui_property_*() mettono l'etichetta a sinistra e il controllo a
 * destra; il layout decide le posizioni. Ogni controllo modifica in place il
 * valore che gli si passa e restituisce true quando cambia. */
#include "app/application.h"
#include "render/text_renderer.h"
#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  char name[64];
  bool visible;
  float exposure;  /* valore trascinabile */
  float opacity;   /* slider */
  int samples;     /* campo intero */
  int quality;     /* menu a tendina */
  UIColor tint;    /* selettore di colore */
} Material;

static void draw(APP *app, void *user_data) {
  Material *m = user_data;
  Font *font = &app->renderer.font;
  UITheme theme = ui_get_theme();
  draw_quad(app, 0, 0, VIRTUAL_W, VIRTUAL_H, theme.editor_background.r,
            theme.editor_background.g, theme.editor_background.b);

  UIPanel panel = ui_panel_begin("material", "Materiale", font,
                                 (UIRect){20, 20, 420, VIRTUAL_H - 40}, 1);
  if (panel.clip_pushed) {
    UIPropertyLayout p = ui_property_layout_begin(panel.content.x, panel.content.y,
                                                  panel.content.w, 1);
    ui_property_text(&p, "name", font, "Nome", m->name, sizeof m->name);
    ui_property_checkbox(&p, "visible", font, "Visibile", &m->visible);

    /* Trascina in orizzontale, oppure clicca per scrivere il valore. */
    UIDragFloatOptions drag = {.speed = 0.01f, .decimals = 2};
    ui_property_drag_float(&p, "exposure", font, "Esposizione", &m->exposure, -4, 4, &drag);

    ui_property_slider(&p, "opacity", font, "Opacità", &m->opacity, 0, 1, NULL);
    ui_property_int(&p, "samples", font, "Campioni", &m->samples, 1, 256);

    static const char *const qualities[] = {"Bassa", "Media", "Alta"};
    ui_property_dropdown(&p, "quality", font, "Qualità", qualities, 3, &m->quality);

    /* Canali mostrati come interi 0..255; il colore resta in virgola mobile. */
    UIColorPickerOptions color = {.integer_channels = true};
    ui_property_color_ex(&p, "tint", font, "Tinta", &m->tint, &color, NULL);

    ui_property_layout_gap(&p, 8);
    char summary[128];
    snprintf(summary, sizeof summary, "%s: esposizione %.2f, opacità %.0f%%",
             m->name, (double)m->exposure, (double)(m->opacity * 100));
    ui_property_note(&p, font, summary);
  }
  ui_panel_end(&panel);
  /* I dropdown aperti vengono disegnati sopra al resto da app_run(). */
}

int main(void) {
  APP app = {0};
  Material material = {.name = "Metallo", .visible = true, .exposure = 1,
                       .opacity = 0.8f, .samples = 16, .quality = 1,
                       .tint = {0.9f, 0.6f, 0.2f}};
  app.title = "Esempio: pannello di proprietà";
  app.settings.video.width = 900;
  app.settings.video.height = 600;
  if (!app_init(&app)) {
    fprintf(stderr, "Avvio fallito: %s\n", app.error.stage ? app.error.stage : "?");
    app_shutdown(&app);
    return EXIT_FAILURE;
  }
  const AppCallbacks callbacks = {.draw = draw};
  app_run(&app, &callbacks, &material);
  int result = app.error.code ? EXIT_FAILURE : EXIT_SUCCESS;
  app_shutdown(&app);
  return result;
}
