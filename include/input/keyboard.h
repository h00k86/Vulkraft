/**
 * @file input/keyboard.h
 * @brief Raccolta degli eventi da tastiera della finestra, un batch per frame.
 *
 * Una sola finestra, sul thread principale. app_run() registra e pubblica gli
 * eventi da sé; queste funzioni servono a chi scrive un ciclo proprio o vuole
 * leggere gli eventi del frame (per esempio per sapere se Shift è premuto).
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "platform/window.h"
#include "input/events.h"

/** @addtogroup app
 *  @{ */

/**
 * @brief Installa le callback da tastiera sulla finestra, prima del polling degli eventi.
 *
 * Callback installate dopo devono richiamare quella restituita dalla piattaforma.
 * @param window Finestra.
 */
void input_keyboard_register(PlatformWindow *window);
/**
 * @brief Ripristina le callback originali, rimuovendo anche quelle installate dopo.
 * @param window Finestra.
 */
void input_keyboard_unregister(PlatformWindow *window);
/**
 * @brief Pubblica gli eventi raccolti come batch del frame; una volta per frame UI.
 *
 * Gli eventi non consumati scadono al frame successivo, così un tasto premuto
 * senza un campo attivo non viene ripetuto più tardi.
 * @param window Finestra.
 */
void input_keyboard_begin_frame(PlatformWindow *window);
/**
 * @brief Eventi del frame corrente, compresi i rilasci.
 * @param count Riceve il numero di eventi.
 * @return Gli eventi, validi fino al prossimo input_keyboard_begin_frame().
 */
InputKeyEvent *input_keyboard_events(size_t *count);
/**
 * @brief Indica se la finestra è senza focus in questo frame.
 *
 * Perdita e ripresa del focus nello stesso batch annullano tutto il batch. Le
 * callback precedenti ricevono comunque tutti gli eventi.
 * @return true per ogni frame pubblicato mentre la finestra non ha il focus.
 */
bool input_keyboard_focus_lost(void);

/** @} */
