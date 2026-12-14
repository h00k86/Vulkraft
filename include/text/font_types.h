/**
 * @file text/font_types.h
 * @brief Tipo opaco del font usato dalla UI.
 */
#pragma once
/** @addtogroup ui_theme
 *  @{ */
/**
 * @brief Font posseduto dal backend; la UI ne prende in prestito il puntatore.
 *
 * Il backend definisce @c struct @c Font e ne fornisce le metriche attraverso
 * UIRenderer: non mescolare font di backend diversi. Tenere vivo il font finché
 * widget, popup o comandi registrati lo usano.
 */
typedef struct Font Font;
/** @} */
