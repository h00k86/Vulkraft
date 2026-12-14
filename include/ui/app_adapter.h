/**
 * @file ui/app_adapter.h
 * @brief Collegamento tra la UI e GraphicsApp (APP).
 *
 * Serve solo a chi usa GraphicsApp con un ciclo di frame proprio: app_run()
 * fa già tutto questo. Un backend indipendente usa invece
 * ui_begin_frame_input() e ui_context_set_renderer().
 */
#pragma once
#include <stdbool.h>
#include "ui/renderer.h"
typedef struct APP APP;
/**
 * @brief Collega il contesto UI di @p app al renderer di GraphicsApp.
 * @param app Applicazione inizializzata; le risorse sono prese in prestito.
 * @return false se @p app non è pronta.
 */
bool ui_bind_app_renderer(APP *app);
/**
 * @brief Collega la clipboard della finestra al contesto UI di @p app.
 * @param app Applicazione; la finestra deve sopravvivere al collegamento.
 * @return false se @p app non è pronta.
 */
bool ui_bind_app_clipboard(APP *app);

/**
 * @brief Tabella del renderer di GraphicsApp.
 * @return Una tabella immutabile; il suo @c user deve essere una APP viva.
 */
const UIRenderer *ui_app_renderer(void);

/**
 * @brief Apre un frame UI con l'input della finestra di @p app.
 *
 * Con un ciclo proprio registrare prima le callback di input_keyboard e
 * input_scroll, poi chiamare questa funzione una volta per frame dopo il
 * polling degli eventi: consuma insieme tastiera e rotella. Il testo arriva
 * come caratteri Unicode e viene salvato in UTF-8; cursore e cancellazione
 * lavorano per carattere, non per grafema. Composizione IME non supportata.
 * @param app Applicazione.
 * @param mouse_x Posizione orizzontale del puntatore, in pixel virtuali.
 * @param mouse_y Posizione verticale del puntatore, in pixel virtuali.
 * @param mouse_down Pulsante principale premuto.
 * @param delta_time Secondi dal frame precedente.
 * @see ui_end_frame()
 */
void ui_begin_frame(APP *app, float mouse_x, float mouse_y, bool mouse_down,
                    float delta_time);
