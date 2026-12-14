/* Esempio 6: solo la UI, senza GraphicsApp né Vulkan.
 *
 *   make examples && ./build/example-standalone_box.out
 *
 * La UI non sa disegnare: chiama le funzioni di un UIRenderer. Qui il
 * "renderer" stampa i comandi come testo, ma nello stesso punto un motore
 * grafico qualsiasi (OpenGL, SDL, un altro Vulkan) disegnerebbe davvero.
 * L'input arriva da UIFrameInput: in un programma vero dalla finestra, qui da
 * tre frame scritti a mano che cliccano il pulsante. */
#include "ui/ui.h"
#include <stdio.h>
#include <string.h>

/* Il backend definisce il proprio font; la UI ne usa solo il puntatore. */
struct Font { float char_width; };

static void quad(void *user, float x, float y, float w, float h, float r, float g, float b) {
  (void)user; (void)r; (void)g; (void)b;
  printf("  rettangolo %4.0f,%4.0f  %4.0f x %3.0f\n", x, y, w, h);
}
static void quad_alpha(void *user, float x, float y, float w, float h,
                       float r, float g, float b, float a) {
  (void)a;
  quad(user, x, y, w, h, r, g, b);
}
static void text(void *user, Font *font, const char *s, float x, float y, float scale,
                 float r, float g, float b) {
  (void)user; (void)font; (void)scale; (void)r; (void)g; (void)b;
  printf("  testo      %4.0f,%4.0f  \"%s\"\n", x, y, s);
}
static void image(void *user, float x, float y, float w, float h, int slot,
                  float u0, float v0, float u1, float v1) {
  (void)user; (void)slot; (void)u0; (void)v0; (void)u1; (void)v1;
  printf("  immagine   %4.0f,%4.0f  %4.0f x %3.0f\n", x, y, w, h);
}
/* Metriche: carattere a larghezza fissa, ascendente pari a 0,8 volte la dimensione. */
static float ascent(void *user, Font *font, float scale) { (void)user; (void)font; return 0.8f * scale; }
static float measure(void *user, Font *font, const char *s, float scale) {
  (void)user;
  return (float)strlen(s) * font->char_width * scale;
}
/* Pila dei clip: qui conta solo la profondità. */
static int clip_depth_value;
static bool clip_push(void *user, float x, float y, float w, float h) {
  (void)user; (void)x; (void)y; (void)w; (void)h;
  ++clip_depth_value;
  return true;
}
static bool clip_pop(void *user) {
  (void)user;
  if (!clip_depth_value) return false;
  --clip_depth_value;
  return true;
}
static int clip_depth(void *user) { (void)user; return clip_depth_value; }

static const UIRenderer printer = {
  .draw_quad = quad, .draw_quad_alpha = quad_alpha, .draw_text_colored = text,
  .draw_textured_quad = image, .font_ascent = ascent, .measure_text_width = measure,
  .text_clip_push = clip_push, .text_clip_pop = clip_pop, .text_clip_depth = clip_depth,
};

int main(void) {
  /* 1. Contesto: creato, collegato al backend e reso corrente. */
  UIContext *ui = ui_context_create();
  if (!ui || !ui_context_set_renderer(ui, &printer, NULL) || !ui_context_set_current(ui)) {
    fprintf(stderr, "Contesto UI non disponibile\n");
    ui_context_destroy(ui);
    return 1;
  }
  Font font = {.char_width = 0.55f};
  int clicks = 0;

  /* 2. Tre frame: puntatore sul pulsante, pressione, rilascio (= clic). */
  const bool pressed[3] = {false, true, false};
  for (int frame = 0; frame < 3; ++frame) {
    printf("frame %d\n", frame + 1);
    UIFrameInput input = {.width = 400, .height = 300, .mouse_x = 45, .mouse_y = 74,
                          .mouse_down = pressed[frame], .delta_time = 1.0f / 60};
    if (!ui_begin_frame_input(&input)) break;

    UIPanel box = ui_panel_begin("box", "Box", &font, (UIRect){20, 20, 240, 120}, 1);
    if (box.clip_pushed) {
      float y = ui_layout_next_row(&box.layout);
      if (ui_button_labeled("box/ok", "OK", &font, ANCHOR_TOP_LEFT, 0, 14,
                            box.content.x, y + 10, NULL))
        ++clicks;
    }
    ui_panel_end(&box);

    ui_end_frame();
  }

  /* 3. Errori registrati dal contesto, poi pulizia. */
  UIErrorInfo error = ui_context_error(ui);
  printf("clic: %d, errore: %s\n", clicks, ui_error_code_name(error.code));
  ui_context_set_current(NULL);
  ui_context_destroy(ui);
  return clicks == 1 && error.code == UI_ERROR_NONE ? 0 : 1;
}
