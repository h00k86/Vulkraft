/**
 * @file math/types.h
 * @brief Vettori di base.
 */
#pragma once

/** @addtogroup ui_layout
 *  @{ */

/** @brief Vettore o punto 2D. */
typedef struct {
    float x; ///< Componente orizzontale.
    float y; ///< Componente verticale.
} Vec2;

/** @brief Vettore o punto 3D. */
typedef struct {
    float x; ///< Prima componente.
    float y; ///< Seconda componente.
    float z; ///< Terza componente.
} Vec3;

/** @} */
