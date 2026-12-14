/**
 * @file render/text_renderer.h
 * @brief Primitive di disegno 2D di GraphicsApp: testo, rettangoli, linee, cerchi e immagini.
 *
 * Le coordinate sono pixel virtuali del canvas (VIRTUAL_W × VIRTUAL_H), con
 * origine in alto a sinistra; i colori sono lineari in [0,1]. Si chiamano
 * durante la callback di disegno di app_run(), nello stesso ordine in cui
 * devono comparire: quello che viene disegnato dopo copre quello prima. I nomi
 * con prefisso "hud" sono mantenuti per compatibilità e disegnano negli stessi
 * batch della UI.
 */
#pragma once

typedef struct APP APP;
#include "math/types.h"
#include "render/font.h"
#include "render/text_anchor.h"
#include <stdbool.h>
#include <stdint.h>

/** @defgroup app_draw Disegno 2D
 *  @brief Primitive di disegno immediate di GraphicsApp.
 *  @{ */

/** @brief Capacità iniziale del buffer dei vertici, che poi cresce se serve. */
#define HUD_INITIAL_VERTEX_CAPACITY 10000u

/**
 * @brief Apre la geometria del frame; la chiama app_run() prima della callback di disegno.
 * @param app Applicazione.
 */
void text_begin(APP *app);
/**
 * @brief Chiude la geometria del frame e la invia alla GPU; la chiama app_run().
 *
 * Se una prenotazione di memoria è fallita il frame viene scartato invece di
 * inviare dati parziali.
 * @param app Applicazione.
 */
void text_end(APP *app);
/** @brief Libera i buffer del disegno 2D; la chiama app_shutdown(). */
void text_renderer_shutdown(void);

/** @brief Statistiche del buffer dei vertici, da text_hud_get_geometry_diagnostics(). */
typedef struct {
  uint32_t vertex_count;          ///< Vertici del frame corrente.
  uint32_t vertex_capacity;       ///< Capacità del buffer.
  uint32_t peak_vertex_count;     ///< Massimo raggiunto.
  uint32_t capacity_growth_count; ///< Volte in cui il buffer è cresciuto.
} HUDGeometryDiagnostics;

/**
 * @brief Legge le statistiche del buffer dei vertici.
 * @param out Riceve le statistiche.
 * @return false con @p out NULL.
 */
bool text_hud_get_geometry_diagnostics(HUDGeometryDiagnostics *out);

/** @brief Gruppo di vertici con lo stesso clip (diagnostica e test). */
typedef struct {
  int first_vertex; ///< Primo vertice.
  int vertex_count; ///< Numero di vertici.
  /** @{ Rettangolo del clip. */
  float clip_x, clip_y, clip_w, clip_h;
  /** @} */
} HUDDrawBatch;

/**
 * @brief Limita il disegno successivo a un rettangolo (annidabile).
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @return false se il rettangolo non è valido o la pila è piena.
 * @note Dentro la UI usare ui_clip_push(), che limita anche l'input.
 */
bool text_clip_push(float x, float y, float w, float h);
/** @brief Chiude l'ultimo clip. @return false se resta solo quello dell'intero canvas. */
bool text_clip_pop(void);
/** @brief Numero di batch del frame. @return Il numero. */
int text_hud_batch_count(void);
/**
 * @brief Restituisce un batch del frame.
 * @param index Indice, 0..text_hud_batch_count()-1.
 * @return Il batch, oppure NULL fuori intervallo.
 */
const HUDDrawBatch *text_hud_batch_at(int index);
/** @brief Verifica che ogni text_clip_push() abbia il suo text_clip_pop(). @return true se bilanciati. */
bool text_clip_stack_balanced(void);
/** @brief Profondità della pila dei clip (1 = solo il canvas). @return La profondità. */
int text_clip_depth(void);

/**
 * @brief Disegna testo bianco.
 * @param app Applicazione.
 * @param font Font (di solito @c &app->renderer.font).
 * @param text Testo UTF-8.
 * @param x Bordo sinistro.
 * @param y Quota della linea di base.
 * @param scale Dimensione del testo in pixel virtuali.
 */
void draw_text(APP *app, Font *font, const char *text, float x, float y,
               float scale);

/**
 * @brief Disegna testo colorato.
 * @param app Applicazione.
 * @param font Font.
 * @param text Testo UTF-8; i caratteri senza glifo usano U+FFFD o '?'.
 * @param x Bordo sinistro.
 * @param y Quota della linea di base (non il bordo superiore).
 * @param scale Dimensione del testo in pixel virtuali.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 * @see @ref hello_box.c "Esempio"
 */
void draw_text_colored(APP *app, Font *font, const char *text,
                       float x, float y, float scale,
                       float r, float g, float b);

/**
 * @brief Disegna testo inclinato attorno alla sua linea di base.
 * @param app Applicazione.
 * @param font Font.
 * @param text Testo UTF-8.
 * @param x Bordo sinistro.
 * @param y Quota della linea di base.
 * @param scale Dimensione del testo.
 * @param degrees Inclinazione in gradi.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 * @param alpha Opacità.
 */
void draw_text_tilted(APP *app, Font *font, const char *text, float x,
                      float y, float scale, float degrees,
                      float r, float g, float b, float alpha);

/**
 * @brief Disegna testo bianco in un angolo del canvas.
 * @param app Applicazione.
 * @param font Font.
 * @param text Testo UTF-8.
 * @param anchor Angolo.
 * @param margin Distanza dai bordi.
 * @param scale Dimensione del testo.
 */
void draw_text_anchored(APP *app, Font *font, const char *text,
                        TextAnchor anchor, float margin, float scale);

/**
 * @brief Misura la larghezza di un testo, con le stesse regole del disegno.
 * @param font Font.
 * @param text Testo UTF-8.
 * @param scale Dimensione del testo.
 * @return La larghezza in pixel virtuali.
 */
float measure_text_width(Font *font, const char *text, float scale);

/**
 * @brief Disegna un rettangolo semitrasparente.
 * @param app Applicazione.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 * @param a Opacità.
 */
void draw_quad_alpha(APP *app, float x, float y, float w, float h, float r,
                     float g, float b, float a);
/**
 * @brief Disegna un rettangolo pieno.
 * @param app Applicazione.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 * @see @ref hello_box.c "Esempio"
 */
void draw_quad(APP *app, float x, float y, float w, float h,
              float r, float g, float b);

/**
 * @brief Disegna una regione di texture in un rettangolo.
 * @param app Applicazione.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @param textureSlot Slot della texture.
 * @param u0 U del bordo sinistro.
 * @param v0 V del bordo superiore.
 * @param u1 U del bordo destro.
 * @param v1 V del bordo inferiore.
 */
void draw_textured_quad(APP *app, float x, float y, float w, float h,
                        int textureSlot, float u0, float v0, float u1,
                        float v1);

/**
 * @brief Disegna un quadrilatero qualsiasi.
 * @param app Applicazione.
 * @param p0 Primo vertice.
 * @param p1 Secondo vertice.
 * @param p2 Terzo vertice.
 * @param p3 Quarto vertice, in ordine attorno al bordo.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 */
void draw_quad_points(APP *app, Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3,
                      float r, float g, float b);

/**
 * @brief Come draw_quad_points(), con i bordi sfumati (antialiasing).
 * @param app Applicazione.
 * @param p0 Primo vertice.
 * @param p1 Secondo vertice.
 * @param p2 Terzo vertice.
 * @param p3 Quarto vertice.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 */
void draw_hud_quad_aa(APP *app, Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3,
                      float r, float g, float b);

/**
 * @brief Calcola i quattro vertici irregolari di un pannello "carta".
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @param seed Seme che sceglie la forma, stabile per lo stesso widget.
 * @param p Riceve i quattro vertici.
 */
void hud_paper_corners(float x, float y, float w, float h, uint32_t seed, Vec2 p[4]);

/**
 * @brief Accento decorativo con texture della skin "carta".
 * @param app Applicazione.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @param focused Variante evidenziata.
 * @param seed Seme della forma.
 * @param textureSlot Slot della texture; -1 lo disattiva.
 */
void draw_hud_trash_swipe(APP *app, float x, float y, float w, float h, bool focused, uint32_t seed,
                          int textureSlot);
/**
 * @brief Pannello della skin "carta".
 * @param app Applicazione.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param w Larghezza.
 * @param h Altezza.
 * @param fill Colore RGBA di riempimento.
 * @param accent Colore RGB del bordo.
 * @param focused Variante evidenziata.
 * @param seed Seme della forma.
 */
void draw_hud_paper_panel(APP *app, float x, float y, float w, float h,
                          const float fill[4], const float accent[3],
                          bool focused, uint32_t seed);
/**
 * @brief Stella decorativa con bordo scuro.
 * @param app Applicazione.
 * @param x Centro, coordinata orizzontale.
 * @param y Centro, coordinata verticale.
 * @param radius Raggio.
 * @param color Colore RGB.
 */
void draw_hud_star_badge(APP *app, float x, float y, float radius,
                         const float color[3]);

/**
 * @brief Disegna un segmento.
 * @param app Applicazione.
 * @param x0 Inizio, coordinata orizzontale.
 * @param y0 Inizio, coordinata verticale.
 * @param x1 Fine, coordinata orizzontale.
 * @param y1 Fine, coordinata verticale.
 * @param thickness Spessore.
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 */
void draw_hud_line(APP *app, float x0, float y0, float x1, float y1,
                   float thickness, float r, float g, float b);

/**
 * @brief Sposta e scala la geometria e i clip successivi.
 * @param ox Spostamento orizzontale.
 * @param oy Spostamento verticale.
 * @param scale Fattore di scala; non positivo = 1. (0, 0, 1) ripristina l'identità.
 */
void text_hud_transform(float ox, float oy, float scale);

/**
 * @brief Disegna un triangolo con un colore RGBA per vertice (sfumato).
 * @param app Applicazione.
 * @param p0 Primo vertice.
 * @param c0 Colore del primo vertice.
 * @param p1 Secondo vertice.
 * @param c1 Colore del secondo vertice.
 * @param p2 Terzo vertice.
 * @param c2 Colore del terzo vertice.
 */
void draw_hud_tri_rgba(APP *app, Vec2 p0, const float c0[4], Vec2 p1,
                       const float c1[4], Vec2 p2, const float c2[4]);
/**
 * @brief Disegna un cerchio pieno o il suo contorno.
 * @param app Applicazione.
 * @param cx Centro, coordinata orizzontale.
 * @param cy Centro, coordinata verticale.
 * @param radius Raggio.
 * @param filled true per un disco pieno.
 * @param thickness Spessore del contorno (se non pieno).
 * @param r Rosso.
 * @param g Verde.
 * @param b Blu.
 */
void draw_hud_circle(APP *app, float cx, float cy, float radius,
                     bool filled, float thickness, float r, float g,
                     float b);

/**
 * @brief Disegna una regione di texture su un quadrilatero qualsiasi.
 * @param app Applicazione.
 * @param p0 Vertice associato a (@p u0, @p v0).
 * @param p1 Vertice associato a (@p u1, @p v0).
 * @param p2 Vertice associato a (@p u1, @p v1).
 * @param p3 Vertice associato a (@p u0, @p v1).
 * @param textureSlot Slot della texture.
 * @param u0 U iniziale.
 * @param v0 V iniziale.
 * @param u1 U finale.
 * @param v1 V finale.
 */
void draw_textured_quad_points(APP *app, Vec2 p0, Vec2 p1, Vec2 p2,
                               Vec2 p3, int textureSlot, float u0, float v0,
                               float u1, float v1);

/**
 * @brief Quadrilatero con texture, UV per vertice e tinta RGBA.
 * @param app Applicazione.
 * @param p Vertici, in ordine attorno al bordo.
 * @param uv Coordinate UV di ogni vertice.
 * @param textureSlot Slot della texture.
 * @param rgba Tinta moltiplicata per la texture.
 */
void draw_textured_quad_uv4(APP *app, const Vec2 p[4], const Vec2 uv[4],
                            int textureSlot, const float rgba[4]);

/**
 * @brief Disco con texture.
 * @param app Applicazione.
 * @param cx Centro, coordinata orizzontale.
 * @param cy Centro, coordinata verticale.
 * @param radius Raggio.
 * @param textureSlot Slot della texture.
 * @param u0 U iniziale.
 * @param v0 V iniziale.
 * @param u1 U finale.
 * @param v1 V finale.
 * @param rgba Tinta.
 */
void draw_textured_disc(APP *app, float cx, float cy, float radius,
                        int textureSlot, float u0, float v0, float u1,
                        float v1, const float rgba[4]);

/**
 * @brief Come draw_textured_quad_points(), con opacità.
 * @param app Applicazione.
 * @param p0 Primo vertice.
 * @param p1 Secondo vertice.
 * @param p2 Terzo vertice.
 * @param p3 Quarto vertice.
 * @param textureSlot Slot della texture.
 * @param u0 U iniziale.
 * @param v0 V iniziale.
 * @param u1 U finale.
 * @param v1 V finale.
 * @param alpha Opacità.
 */
void draw_textured_quad_points_alpha(APP *app, Vec2 p0, Vec2 p1, Vec2 p2,
                                     Vec2 p3, int textureSlot, float u0,
                                     float v0, float u1, float v1,
                                     float alpha);

/** @} */
