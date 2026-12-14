/**
 * @file text/anchor.h
 * @brief Angoli di riferimento per posizionare testo e widget sul canvas.
 */
#pragma once

/** @addtogroup ui_buttons
 *  @{ */

/** @brief Angolo del canvas da cui si misura una posizione. */
typedef enum {
    ANCHOR_TOP_LEFT,     ///< In alto a sinistra: la posizione è assoluta.
    ANCHOR_TOP_RIGHT,    ///< In alto a destra.
    ANCHOR_BOTTOM_LEFT,  ///< In basso a sinistra.
    ANCHOR_BOTTOM_RIGHT, ///< In basso a destra.
    ANCHOR_CENTER        ///< Centro del canvas; il margine viene ignorato.
} TextAnchor;

/** @} */
