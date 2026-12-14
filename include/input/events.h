/**
 * @file input/events.h
 * @brief Eventi da tastiera portabili, consegnati alla UI una volta per frame.
 *
 * I codici dei tasti (PLATFORM_KEY_*), delle azioni (PLATFORM_PRESS,
 * PLATFORM_RELEASE, PLATFORM_REPEAT) e dei modificatori (PLATFORM_MOD_SHIFT,
 * PLATFORM_MOD_CONTROL, PLATFORM_MOD_ALT) sono in platform/key_codes.h.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "platform/key_codes.h"

/** @addtogroup ui_frame
 *  @{ */

/** @brief Numero massimo di eventi raccolti in un frame. */
#define INPUT_KEYBOARD_CAPACITY 1024
/** @brief Tipo di evento. */
typedef enum {
  INPUT_KEY,      ///< Tasto fisico premuto, ripetuto o rilasciato.
  INPUT_CHARACTER ///< Carattere Unicode prodotto dalla tastiera (testo).
} InputEventKind;
/** @brief Un evento da tastiera. */
typedef struct {
  InputEventKind kind; ///< Tipo.
  int key;             ///< Tasto PLATFORM_KEY_* (solo INPUT_KEY).
  int action;          ///< PLATFORM_PRESS, PLATFORM_REPEAT o PLATFORM_RELEASE (solo INPUT_KEY).
  int mods;            ///< Modificatori PLATFORM_MOD_* premuti, combinati in OR (solo INPUT_KEY).
  uint32_t codepoint;  ///< Carattere (solo INPUT_CHARACTER).
  bool consumed;       ///< Un widget ha già usato l'evento.
} InputKeyEvent;

/** @} */
