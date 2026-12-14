/**
 * @file ui/renderer.h
 * @brief Interfaccia del backend di disegno della UI.
 *
 * La UI non dipende da Vulkan né da APP: disegna attraverso questa tabella di
 * callback, collegata con ui_context_set_renderer(). GraphicsApp fornisce la
 * propria (ui_app_renderer()); un'applicazione con un altro motore grafico
 * implementa queste funzioni.
 */
#pragma once
#include "text/font_types.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Backend sincrono di disegno e misura del testo.
 *
 * Le callback sono obbligatorie salvo quelle indicate come opzionali. La
 * tabella viene copiata; @c user e le risorse restano del chiamante. Le
 * coordinate sono pixel virtuali, i colori sono lineari in [0,1].
 * @see ui_context_set_renderer(), @ref standalone_box.c "Esempio"
 */
typedef struct {
  /** Rettangolo pieno opaco. */
  void (*draw_quad)(void *user, float x, float y, float w, float h, float r, float g, float b);
  /** Rettangolo pieno con opacità @p a. */
  void (*draw_quad_alpha)(void *user, float x, float y, float w, float h, float r, float g, float b, float a);
  /** Testo UTF-8 con la linea di base a quota @p y; @p scale è la dimensione in pixel virtuali. */
  void (*draw_text_colored)(void *user, Font *font, const char *text, float x, float y, float scale, float r, float g, float b);
  /** Rettangolo con una regione (@p u0, @p v0)-(@p u1, @p v1) della texture @p textureSlot. */
  void (*draw_textured_quad)(void *user, float x, float y, float w, float h, int textureSlot, float u0, float v0, float u1, float v1);
  /** Opzionale (skin "carta"): pannello decorato; NULL usa un rettangolo. */
  void (*draw_hud_paper_panel)(void *user, float x, float y, float w, float h, const float fill[4], const float accent[3], bool focused, uint32_t seed);
  /** Opzionale (skin "carta"): accento decorativo con texture; NULL usa un'immagine semplice. */
  void (*draw_hud_trash_swipe)(void *user, float x, float y, float w, float h, bool focused, uint32_t seed, int textureSlot);
  /** Ascendente del font alla dimensione @p scale, in pixel virtuali. */
  float (*font_ascent)(void *user, Font *font, float scale);
  /** Larghezza del testo alla dimensione @p scale, in pixel virtuali. */
  float (*measure_text_width)(void *user, Font *font, const char *text, float scale);
  /** Apre un clip rettangolare annidato; in caso di errore la pila non deve cambiare. */
  bool (*text_clip_push)(void *user, float x, float y, float w, float h);
  /** Chiude l'ultimo clip; in caso di errore la pila non deve cambiare. */
  bool (*text_clip_pop)(void *user);
  /** Profondità della pila dei clip. */
  int (*text_clip_depth)(void *user);
  /** Opzionale: dimensioni di una texture; assente = false, uscite invariate. */
  bool (*texture_manager_get_size)(void *user, int slot, int *outW, int *outH);
  /** Opzionale: carica un'immagine di anteprima e ne restituisce lo slot (-1 se non supportato).
   *  Va fornita insieme a @c texture_manager_preview_clear e richiede @c texture_manager_get_size. */
  int (*texture_manager_preview_load)(void *user, const char *path);
  /** Opzionale: libera l'anteprima; presente se e solo se c'è @c texture_manager_preview_load. */
  void (*texture_manager_preview_clear)(void *user);
} UIRenderer;
