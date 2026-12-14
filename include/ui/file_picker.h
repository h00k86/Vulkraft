/**
 * @file ui/file_picker.h
 * @brief Selettore di file opzionale (modulo separato, libreria libui_picker).
 *
 * Il chiamante sceglie radice, filtri e cosa fare del percorso confermato; il
 * picker gestisce navigazione, selezione, ricerca e cattura dell'input. Per il
 * collegamento vedi docs/UI_FILE_PICKER.md.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "text/font_types.h"

/** @defgroup ui_file_picker Selettore di file
 *  @brief Apertura, salvataggio e scelta di cartelle dentro una radice di progetto.
 *  @{ */

/** @brief Cosa sceglie il picker. */
typedef enum {
  UI_FILE_PICKER_OPEN,      ///< Un file esistente.
  UI_FILE_PICKER_SAVE,      ///< Un nome di file da scrivere (chiede conferma per sovrascrivere).
  UI_FILE_PICKER_DIRECTORY, ///< Una cartella.
} UIFilePickerMode;

/** @brief Numero massimo di estensioni in UIFilePickerRequest::extensions. */
#define UI_FILE_PICKER_MAX_EXTENSIONS 16
/** @brief Capacità di un'estensione, terminatore compreso. */
#define UI_FILE_PICKER_EXTENSION_CAPACITY 24

/** @brief Richiesta di apertura del picker; copiata da ui_file_picker_open(). */
typedef struct {
    UIFilePickerMode mode;         ///< Cosa scegliere.
    const char *root_directory;    ///< Radice: non si può uscire da qui.
    const char *initial_directory; ///< Cartella iniziale, dentro la radice; NULL = radice.
    const char *extension;         ///< Filtro singolo, per esempio ".png"; NULL accetta tutti i file.
    const char *initial_name;      ///< Nome proposto in SAVE; può essere NULL.
    bool image_preview;            ///< Mostra un'anteprima GPU del file selezionato.
    /** Chiave di preferiti e recenti (per esempio "models"); NULL = nessuna.
     *  1..31 caratteri [A-Za-z0-9._-], senza '.' iniziale, altrimenti la
     *  richiesta viene rifiutata. I percorsi sono salvati relativi alla radice
     *  in `<config utente>/picker_<chiave>.txt`. */
    const char *favorites_key;
    /** Elenco di estensioni, che sostituisce @c extension: 1..16 suffissi che
     *  iniziano con '.', al massimo 23 byte, con maiuscole distinte. Le cartelle
     *  restano visibili. In SAVE un suffisso accettato viene conservato, uno
     *  mancante viene aggiunto solo se @c default_extension è nell'elenco, uno
     *  non accettato viene rifiutato. */
    const char *const *extensions;
    int extension_count;           ///< Numero di estensioni; 0 = usa @c extension.
    const char *default_extension; ///< Estensione aggiunta in SAVE se il nome non ne ha una.
    /** Widget che riceve il focus alla chiusura, quando il picker è aperto da
     *  una barra o un menu ma la modifica deve tornare a un documento. */
    const char *return_focus;
    bool resume_editing; ///< Riapre la modifica del widget di @c return_focus.
} UIFilePickerRequest;

/**
 * @brief Apre il picker.
 * @param id Identificatore stabile.
 * @param title Titolo della finestra.
 * @param request Richiesta, copiata; una richiesta non valida non apre nulla.
 * @see ui_file_picker_draw()
 */
void ui_file_picker_open(const char *id, const char *title,
                         const UIFilePickerRequest *request);
/**
 * @brief Indica se il picker con questo id è aperto.
 * @param id Id passato a ui_file_picker_open().
 * @return true se aperto.
 */
bool ui_file_picker_is_open(const char *id);
/** @brief Chiude il picker come il pulsante Annulla (utile in strumenti e test). */
void ui_file_picker_cancel(void);
/**
 * @brief Disegna il picker aperto; chiamare a ogni frame, dopo il resto dell'interfaccia.
 *
 * Il contenuto delle cartelle viene letto solo all'apertura e quando si
 * naviga, mai durante il disegno.
 * @param font Font.
 * @param out_path Riceve il percorso assoluto confermato.
 * @param out_path_size Capacità di @p out_path.
 * @return true una sola volta, quando l'utente conferma.
 */
bool ui_file_picker_draw(Font *font, char *out_path,
                         size_t out_path_size);
/**
 * @brief Percorso evidenziato ma non ancora confermato, per anteprime dal vivo.
 * @param id Id del picker.
 * @param out_path Riceve il percorso assoluto.
 * @param out_path_size Capacità di @p out_path.
 * @return true se un file è evidenziato.
 */
bool ui_file_picker_selected_path(const char *id, char *out_path, size_t out_path_size);

/** @} */
