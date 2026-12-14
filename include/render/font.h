/**
 * @file render/font.h
 * @brief Font bitmap MSDF di GraphicsApp: glifi, metriche e caricamento.
 */
#ifndef FONT_H
#define FONT_H

#include <stdint.h>
#include "text/font_types.h"

/** @addtogroup app_draw
 *  @{ */

/** @brief Numero massimo di glifi in un Font. */
#define MAX_GLYPHS 512


/** @brief Un glifo: avanzamento, riquadro e coordinate nell'atlante. */
typedef struct {

    uint32_t unicode; ///< Carattere Unicode.

    float advance; ///< Avanzamento del cursore, in unità della dimensione del testo.


    /** @{ Riquadro del glifo rispetto al cursore e alla linea di base
     *  (planeBounds del JSON), in unità della dimensione del testo. */
    float plane_left;
    float plane_bottom;
    float plane_right;
    float plane_top;
    /** @} */


    /** @{ Coordinate UV del glifo nell'atlante. */
    float u0;
    float v0;
    float u1;
    float v1;
    /** @} */

} Glyph;


/** @brief Font caricato da font_load(); quello predefinito è in @c app->renderer.font. */
struct Font {

    Glyph glyphs[MAX_GLYPHS]; ///< Glifi, ordinati per carattere Unicode.
    uint32_t glyph_count;     ///< Numero di glifi.

    uint32_t atlas_width;  ///< Larghezza dell'atlante in pixel.
    uint32_t atlas_height; ///< Altezza dell'atlante in pixel.
    float ascender;        ///< Ascendente, in unità della dimensione del testo.
};


/**
 * @brief Cerca il glifo esatto di un carattere.
 * @param font Font.
 * @param unicode Carattere.
 * @return Il glifo, oppure NULL se manca.
 */
Glyph *font_get(Font *font, uint32_t unicode);
/**
 * @brief Cerca il glifo di un carattere, con ripiego su U+FFFD e poi su '?'.
 * @param font Font.
 * @param unicode Carattere.
 * @return Il glifo, oppure NULL se mancano anche i ripieghi.
 */
Glyph *font_get_fallback(Font *font, uint32_t unicode);

/**
 * @brief Carica i metadati di un font MSDF (JSON di msdf-atlas-gen).
 * @param font Font da riempire.
 * @param json_file Percorso del JSON.
 * @param atlas_width Larghezza dell'atlante in pixel.
 * @param atlas_height Altezza dell'atlante in pixel.
 * @return 1 se riuscito, 0 altrimenti.
 */
int font_load(Font *font, const char *json_file,
              uint32_t atlas_width,
              uint32_t atlas_height);
/**
 * @brief Come font_load(), per un font che occupa una parte di un atlante condiviso.
 * @param font Font da riempire.
 * @param json_file Percorso del JSON.
 * @param atlas_width Larghezza dell'atlante in pixel.
 * @param atlas_height Altezza dell'atlante in pixel.
 * @param offset_x Spostamento orizzontale in pixel della regione del font nell'atlante; non negativo.
 * @return 1 se riuscito, 0 altrimenti.
 */
int font_load_at(Font *font, const char *json_file, uint32_t atlas_width,
                 uint32_t atlas_height, float offset_x);

/** @} */

#endif
