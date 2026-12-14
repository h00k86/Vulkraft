/**
 * @file ui/error.h
 * @brief Errori della UI, registrati nel contesto senza allocazioni.
 *
 * Usati dall'ammissione del frame e dai widget con stato. Backend e draw list
 * hanno propri codici più specifici.
 * @see ui_context_error(), ui_begin_frame_input_status()
 */
#pragma once
/** @addtogroup ui_context
 *  @{ */

/** @brief Capacità dell'id copiato in UIErrorInfo, terminatore compreso. */
#define UI_ERROR_ID_CAPACITY 256
/** @brief Categoria dell'errore. */
typedef enum {
  UI_ERROR_NONE, UI_ERROR_ARGUMENT, UI_ERROR_STATE, UI_ERROR_LIMIT, UI_ERROR_MEMORY
} UIErrorCode;
/**
 * @brief Operazione che ha prodotto l'errore.
 *
 * Le nuove operazioni vengono aggiunte in coda: i valori esistenti non cambiano.
 */
typedef enum {
  UI_OPERATION_NONE, UI_OPERATION_CONTEXT, UI_OPERATION_BEGIN_FRAME,
  UI_OPERATION_BUTTON, UI_OPERATION_TEXT_FIELD, UI_OPERATION_DROPDOWN,
  UI_OPERATION_MENU_ROOT, UI_OPERATION_MENU_SUBMIT, UI_OPERATION_MENU_CHILD,
  UI_OPERATION_ID_STACK, UI_OPERATION_COLOR_PICKER, UI_OPERATION_TEXT_EDITOR,
  UI_OPERATION_SCROLL, UI_OPERATION_COLLAPSIBLE_HEADER, UI_OPERATION_MODAL,
  UI_OPERATION_SLIDER, UI_OPERATION_FLOAT_FIELD, UI_OPERATION_SECTION,
  UI_OPERATION_TABLE, UI_OPERATION_DRAG_FLOAT
} UIErrorOperation;
/** @brief Primo errore registrato da un contesto. */
typedef struct {
  UIErrorCode code;           ///< Categoria; UI_ERROR_NONE se non ci sono errori.
  UIErrorOperation operation; ///< Operazione che ha fallito.
  char widget_id[UI_ERROR_ID_CAPACITY]; ///< Id del widget coinvolto (copia troncata, terminata da NUL), o vuoto.
} UIErrorInfo;
/**
 * @brief Nome leggibile di un codice d'errore, per i log.
 * @param code Codice.
 * @return Una stringa statica, per esempio "UI_ERROR_LIMIT".
 */
const char *ui_error_code_name(UIErrorCode code);

/** @} */
