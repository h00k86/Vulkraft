/**
 * @file ui/draw_list.h
 * @brief Registrazione dei comandi di disegno della UI per riprodurli dopo.
 *
 * Una draw list si collega al contesto come backend (ui_draw_list_renderer()),
 * registra i comandi del frame e li riproduce sul backend vero con
 * ui_draw_list_replay(): utile quando il disegno avviene in un altro momento
 * del frame. Vedi docs/UI_DRAW_LIST.md.
 */
#pragma once
#include "ui/renderer.h"
#include <stddef.h>

/** @defgroup ui_draw_list Draw list
 *  @brief Registra e riproduce i comandi di disegno.
 *  @{ */

/** @brief Draw list opaca. */
typedef struct UIDrawList UIDrawList;
/** @brief Esito delle operazioni della draw list. */
typedef enum {
  UI_DRAW_LIST_OK, UI_DRAW_LIST_STATE, UI_DRAW_LIST_MEMORY,
  UI_DRAW_LIST_LIMIT, UI_DRAW_LIST_CLIP, UI_DRAW_LIST_RESOURCE
} UIDrawListError;
/**
 * @brief Crea una draw list che riproduce su @p target.
 *
 * Testi e array vengono copiati in un'area riusata (fino a 16 MiB).
 * @param target Backend di destinazione, con le stesse callback richieste da un contesto.
 * @param user Puntatore del backend; in prestito, come font e texture, fino a replay o discard.
 * @return La draw list, oppure NULL.
 */
UIDrawList *ui_draw_list_create(const UIRenderer *target, void *user);
/**
 * @brief Distrugge la draw list. Scollegarla dal contesto prima.
 * @param list Draw list; NULL ammesso.
 */
void ui_draw_list_destroy(UIDrawList *list);
/**
 * @brief Tabella da collegare al contesto con ui_context_set_renderer(), passando la draw list come @c user.
 * @return Una tabella statica.
 */
const UIRenderer *ui_draw_list_renderer(void);
/**
 * @brief Inizia una registrazione: scarta i comandi precedenti e azzera gli errori.
 *
 * Chiamare dopo che il backend di destinazione ha iniziato il frame, mai
 * durante un replay o una callback.
 * @param list Draw list.
 * @return false durante un replay o con @p list NULL.
 */
bool ui_draw_list_begin(UIDrawList *list);
/**
 * @brief Abbandona i comandi registrati senza iniziare una nuova registrazione.
 *
 * Conserva la memoria e il primo errore fino a ui_draw_list_begin(). Non annulla
 * disegni già inviati al backend. Ripetibile.
 * @param list Draw list.
 * @return false con @p list NULL o durante un replay.
 */
bool ui_draw_list_discard(UIDrawList *list);
/**
 * @brief Riproduce i comandi sul backend di destinazione, una volta per registrazione.
 * @param list Draw list, con i clip bilanciati.
 * @return false se il backend fallisce: la geometria parziale del frame va scartata.
 */
bool ui_draw_list_replay(UIDrawList *list);
/**
 * @brief Primo errore della registrazione, conservato fino a ui_draw_list_begin().
 *
 * Dopo un errore i nuovi disegni e caricamenti vengono rifiutati.
 * @param list Draw list.
 * @return L'errore, oppure UI_DRAW_LIST_OK.
 */
UIDrawListError ui_draw_list_error(const UIDrawList *list);
/**
 * @brief Numero di comandi registrati.
 * @param list Draw list.
 * @return Il numero.
 */
size_t ui_draw_list_count(const UIDrawList *list);

/** @} */
