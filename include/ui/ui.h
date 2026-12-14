/**
 * @file ui/ui.h
 * @brief API pubblica dell'UI immediate-mode: contesto, frame, tema, layout e widget.
 *
 * Ogni widget si chiama una volta per frame, tra ui_begin_frame_input() (o
 * ui_begin_frame() di GraphicsApp) e ui_end_frame(), sul thread principale e
 * sul contesto corrente. Lo stato dei widget (hover, focus, trascinamento) è
 * conservato dal contesto e indicizzato per @c id; i valori (testo, numeri,
 * selezioni) appartengono sempre al chiamante e vengono letti e scritti in
 * place.
 *
 * Gli @c id sono stringhe stabili, al massimo 255 byte, uniche nella vista:
 * non derivarle dalla geometria. ui_push_id() e ui_scoped_id() compongono id
 * gerarchici. Le coordinate sono pixel virtuali del canvas, con origine in
 * alto a sinistra.
 *
 * Errori di argomento e limiti di capacità non interrompono il frame: vengono
 * registrati nel contesto e letti con ui_context_error().
 *
 * @see @ref ui_examples "Esempi" per programmi completi.
 */
#pragma once

#include "math/types.h"
#include "text/font_types.h"
#include "ui/renderer.h"
#include "ui/error.h"
#include "ui/version.h"
#include "text/anchor.h"
#include <stdbool.h>
#include "input/events.h"

/** @defgroup ui_context Contesto
 *  @brief Creazione, selezione e diagnostica del contesto UI.
 *  @{ */

/**
 * @brief Contesto UI opaco, posseduto dal chiamante.
 *
 * Le API dei widget usano il contesto corrente, selezionato esplicitamente con
 * ui_context_set_current(): non esiste un contesto implicito. Reset, destroy e
 * cambio di contesto falliscono se interromperebbero un frame aperto. Completare
 * il submit del renderer prima di cambiare contesto (geometria e texture sono
 * condivise) e distruggere i contesti prima delle risorse prese in prestito dal
 * backend.
 */
typedef struct UIContext UIContext;

/**
 * @brief Crea un contesto UI vuoto, senza backend collegato.
 * @return Il nuovo contesto, oppure NULL se la memoria non basta.
 * @note Non diventa corrente: chiamare ui_context_set_current().
 * @see ui_context_destroy()
 */
UIContext *ui_context_create(void);

/**
 * @brief Collega un backend di disegno al contesto.
 *
 * La tabella viene copiata. Libera l'eventuale preview GPU con il backend
 * precedente; ui_context_reset() conserva questo collegamento.
 * @param context Contesto da configurare.
 * @param renderer Tabella delle callback, oppure NULL per scollegare il backend.
 * @param user Puntatore passato a ogni callback; deve sopravvivere al collegamento.
 * @return false se la tabella è incompleta o un frame è aperto.
 * @see UIRenderer
 */
bool ui_context_set_renderer(UIContext *context, const UIRenderer *renderer, void *user);

/**
 * @brief Restituisce il contesto corrente.
 * @return Il contesto selezionato, oppure NULL se nessuno lo è.
 */
UIContext *ui_context_get_current(void);

/**
 * @brief Seleziona il contesto usato dalle API dei widget.
 * @param context Contesto da rendere corrente, oppure NULL per deselezionare.
 * @return false se un frame è aperto sul contesto corrente.
 * @note Il cambio rilascia la preview GPU transiente.
 */
bool ui_context_set_current(UIContext *context);

/**
 * @brief Riporta il contesto allo stato iniziale.
 *
 * Azzera lo stato dei widget, tema, callback di feedback e notifiche;
 * conserva il backend e la clipboard collegati.
 * @param context Contesto da azzerare.
 * @return false se un frame è aperto.
 */
bool ui_context_reset(UIContext *context);

/**
 * @brief Distrugge il contesto e libera la sua memoria.
 * @param context Contesto da distruggere; NULL è ammesso e non fa nulla.
 * @return false se un frame è aperto (il contesto non viene distrutto).
 * @warning Un puntatore già distrutto non va riutilizzato.
 */
bool ui_context_destroy(UIContext *context);

/**
 * @brief Restituisce il primo errore registrato dal contesto.
 *
 * Le chiamate riuscite non cancellano l'errore. Il valore restituito è una
 * copia indipendente da chiamate e reset successivi. Gli errori di ammissione
 * del frame usano invece ui_begin_frame_input_status() e lasciano il contesto
 * invariato.
 * @param context Contesto da interrogare.
 * @return L'errore; con @p context NULL, ARGUMENT con operazione CONTEXT.
 * @see ui_context_clear_error()
 */
UIErrorInfo ui_context_error(const UIContext *context);

/**
 * @brief Cancella l'errore registrato, così il prossimo viene conservato.
 * @param context Contesto; NULL non fa nulla.
 */
void ui_context_clear_error(UIContext *context);

/**
 * @brief Clipboard dell'host, usata da copia, taglia e incolla dei campi di testo.
 *
 * Callback NULL significano clipboard non disponibile. Si chiamano sul thread
 * principale e non devono richiamare la UI.
 */
typedef struct {
    /** Legge il testo: imposta @p text a uno span UTF-8 in prestito (senza
     *  NUL obbligatorio) e @p bytes alla lunghezza, valido fino a @c release.
     *  Dopo una lettura riuscita @c release, se presente, viene chiamata una
     *  sola volta, anche se il testo viene rifiutato. */
    bool (*read)(void *user, const char **text, size_t *bytes);
    /** Rilascia il testo restituito da @c read. */
    void (*release)(void *user, const char *text);
    /** Scrive una stringa terminata da NUL, in prestito per la chiamata.
     *  Restituire false lascia intatto il testo di un taglia. */
    bool (*write)(void *user, const char *text);
} UIClipboard;

/**
 * @brief Collega la clipboard dell'host al contesto.
 * @param context Contesto da configurare.
 * @param clipboard Tabella copiata; NULL scollega.
 * @param user Puntatore passato alle callback; deve sopravvivere al collegamento.
 * @return false durante un frame aperto o con argomenti non validi.
 * @note Il reset conserva il collegamento.
 */
bool ui_context_set_clipboard(UIContext *context, const UIClipboard *clipboard, void *user);

/** @} */

/** @defgroup ui_theme Tema e colori
 *  @brief Palette, metriche e conversioni di colore.
 *  @{ */

/** @brief Colore RGB lineare, componenti in [0,1]. */
typedef struct {
    /** @{ Componenti rossa, verde e blu, in spazio lineare. */
    float r, g, b;
    /** @} */
} UIColor;

/**
 * @brief Tema: colori e metriche di base usati da tutti i widget.
 *
 * Le metriche sono pixel virtuali a scala 1; i widget le moltiplicano per il
 * proprio parametro @c scale.
 * @see ui_set_theme(), ui_theme_dark()
 */
typedef struct {
    UIColor button_normal;  ///< Sfondo del pulsante a riposo.
    UIColor button_hover;   ///< Sfondo del pulsante sotto il puntatore.
    UIColor button_pressed; ///< Sfondo del pulsante premuto.
    UIColor button_border;  ///< Bordo del pulsante.
    UIColor text;           ///< Testo principale.

    /** @{ Colori dell'interfaccia: sfondo dell'editor, pannelli e
     *  intestazioni, campi a riposo e sotto il puntatore. */
    UIColor editor_background, panel, panel_header, field, field_hover;
    /** @} */
    /** @{ Colori di stato: selezione, disabilitato, testo secondario,
     *  accento, avviso, errore, successo. */
    UIColor selected, disabled, text_muted, accent, warning, error, success;
    /** @} */
    /** @{ Bordi, separatori e azioni distruttive. */
    UIColor border, separator, danger;
    /** @} */

    /** @{ Altezze di riga, pulsante, pulsante compatto e campo. */
    float row_height, button_height, compact_button_height, field_height;
    /** @} */
    /** @{ Spaziature: padding dei pannelli, tra righe, tra sezioni e rientro. */
    float panel_padding, row_spacing, section_spacing, indent;
    /** @} */
    /** @{ Distanza etichetta-valore, larghezza della barra di scorrimento,
     *  spessore dei bordi. */
    float label_value_gap, scrollbar_width, border_thickness;
    /** @} */
    /** @{ Spessore dei separatori, padding di popup e modali. */
    float separator_thickness, popup_padding, modal_padding;
    /** @} */
    /** @{ Altezze di menu, intestazione dei pannelli e barra di stato. */
    float menu_height, panel_header_height, status_height;
    /** @} */
    /** @{ Altezza della traccia degli slider e larghezza dei campi numerici. */
    float slider_track_height, numeric_field_width;
    /** @} */
    /** @{ Moltiplicatori del testo: normale, secondario, titoli di sezione. */
    float text_scale, secondary_text_scale, section_text_scale;
    /** @} */
    bool paper_panels; ///< Skin "carta" opzionale; i temi predefiniti restano piatti.
} UITheme;

/** @} */

/** @defgroup ui_buttons Pulsanti, caselle e icone
 *  @brief Pulsanti testuali, caselle di spunta, interruttori, radio e icone.
 *  @{ */

/**
 * @brief Stile opzionale di un pulsante o di un campo; tutti zero = stile del tema.
 */
typedef struct {
    float min_width;  ///< Larghezza minima; 0 = adatta al testo.
    float max_width;  ///< Larghezza massima; 0 = nessuna. Il testo oltre viene troncato con "...".
    float min_height; ///< Altezza minima; 0 = dal font.
    float padding_x;  ///< Padding orizzontale; 0 = dal tema.
    float padding_y;  ///< Padding verticale; 0 = dal tema.
    float border;     ///< Spessore del bordo; 0 = dal tema, negativo = nessun bordo.

    bool disabled;   ///< Non cliccabile, disegnato con i colori disabilitati.
    bool selected;   ///< Evidenziato come selezionato.
    bool danger;     ///< Colori da azione distruttiva.
    bool align_left; ///< Testo allineato a sinistra invece che centrato.

    bool has_custom_color; ///< Usa i quattro colori seguenti invece di quelli del tema.
    UIColor color_normal;  ///< Sfondo a riposo (con @c has_custom_color).
    UIColor color_hover;   ///< Sfondo sotto il puntatore (con @c has_custom_color).
    UIColor color_pressed; ///< Sfondo premuto (con @c has_custom_color).
    UIColor color_border;  ///< Bordo (con @c has_custom_color).
    bool has_custom_text;  ///< Usa @c color_text invece di @c theme.text.
    UIColor color_text;    ///< Colore del testo (con @c has_custom_text).
} UIButtonStyle;

/** @} */

/** @ingroup ui_layout
 *  @brief Rettangolo in pixel virtuali, origine in alto a sinistra. */
typedef struct {
    /** @{ Angolo in alto a sinistra (@c x, @c y), larghezza @c w e altezza @c h. */
    float x, y, w, h;
    /** @} */
} UIRect;

/** @addtogroup ui_buttons
 *  @{ */

/** @brief Icone disegnate con geometria, indipendenti dai glifi del font. */
typedef enum { UI_ICON_NONE, UI_ICON_CAMERA, UI_ICON_EYE, UI_ICON_LOCK,
  UI_ICON_UNLOCK, UI_ICON_FOLDER, UI_ICON_FILE, UI_ICON_PLUS, UI_ICON_MINUS,
  UI_ICON_CLOSE, UI_ICON_PLAY, UI_ICON_PAUSE, UI_ICON_TEXTURE,
  UI_ICON_MOVE, UI_ICON_ROTATE, UI_ICON_SCALE, UI_ICON_COUNT } UIIconKind;

/** @brief Icona: un tipo predefinito, oppure una regione di texture (UI_ICON_TEXTURE). */
typedef struct {
  UIIconKind kind;  ///< Tipo di icona.
  int texture_slot; ///< Slot della texture del renderer (solo UI_ICON_TEXTURE), in prestito per la chiamata.
  /** @{ Coordinate UV della regione nella texture (solo UI_ICON_TEXTURE). */
  float u0,v0,u1,v1;
  /** @} */
} UIIcon;

/**
 * @brief Pulsante con icona, ed eventuale etichetta, in un rettangolo assoluto.
 *
 * Per una descrizione al passaggio del puntatore abbinare ui_tooltip() con lo
 * stesso id e lo stesso rettangolo.
 * @param id Identificatore stabile.
 * @param font Font dell'etichetta; serve solo se @p label non è vuota.
 * @param bounds Area del pulsante.
 * @param icon Icona da disegnare.
 * @param label Testo accanto all'icona; NULL o vuoto = solo icona.
 * @param style Colori, selezione e disabilitazione; la geometria viene da @p bounds. Può essere NULL.
 * @return true nel frame in cui il pulsante viene attivato (clic, Invio o Spazio).
 */
bool ui_icon_button(const char *id,Font *font,UIRect bounds,const UIIcon *icon,
                    const char *label,const UIButtonStyle *style);

/** @} */

/** @defgroup ui_collections Liste, alberi, tabelle e schede
 *  @brief Viste su righe possedute dal chiamante.
 *
 *  Righe e selezione appartengono al chiamante; gli indici si riferiscono ai
 *  suoi array, quindi la selezione va rimappata quando le righe vengono
 *  ordinate o rimosse. Ogni vista è una sola fermata di Tab; Su/Giù/Home/Fine
 *  selezionano. Lo stato di scorrimento appartiene al contesto corrente.
 *  @{ */

/** @brief Riga di ui_list(). */
typedef struct {
  /** @{ Id stabile e unico nella vista; testo mostrato. */
  const char *id,*label;
  /** @} */
  bool disabled; ///< Riga non selezionabile.
} UIListItem;

/**
 * @brief Nodo di ui_tree(), in ordine anticipato (pre-order).
 *
 * Il primo nodo ha profondità 0, la profondità massima è 64 e ogni nodo può
 * scendere al massimo di un livello rispetto al precedente: i figli sono i
 * nodi successivi più profondi.
 */
typedef struct {
  /** @{ Id stabile e unico nella vista; testo mostrato. */
  const char *id,*label;
  /** @} */
  int depth; ///< Livello nell'albero, da 0.
  /** @{ Ramo aperto (aggiornato dal widget); nodo non selezionabile. */
  bool expanded,disabled;
  /** @} */
} UITreeNode;

/** @brief Risultato di ui_list() e ui_tree(); gli indici valgono -1 se non applicabili. */
typedef struct {
  /** @{ Selezione cambiata in questo frame; un ramo è stato aperto o chiuso. */
  bool selection_changed,expansion_changed;
  /** @} */
  int activated_index; ///< Riga attivata con Invio o Spazio.
  int clicked_index;   ///< Riga cliccata, anche se era già selezionata; esclude freccette e azioni.
  int accessory_index; ///< Azione attivata, come indice in UITreeOptions::accessories.
} UICollectionResult;

/**
 * @brief Pulsante d'azione allineato a destra su una riga dell'albero.
 *
 * Non seleziona, attiva né espande la riga; una riga disabilitata disabilita
 * le sue azioni. Solo le azioni visibili diventano fermate di Tab aggiuntive.
 */
typedef struct {
  int node_index; ///< Nodo a cui appartiene l'azione.
  const char *id; ///< Id unico per nodo.
  UIIcon icon;    ///< Icona del pulsante.
  /** @{ Etichetta opzionale e testo del suggerimento. */
  const char *label,*tooltip;
  /** @} */
  /** @{ Pulsante evidenziato; pulsante disabilitato. */
  bool selected,disabled;
  /** @} */
} UITreeAccessory;

/** @brief Opzioni di ui_tree_ex(). Array e stringhe sono in prestito per la chiamata. */
typedef struct {
  const UITreeAccessory *accessories; ///< Azioni delle righe, nell'ordine di disegno.
  int accessory_count;                ///< Numero di azioni.
  float accessory_width; ///< Larghezza di ogni azione; 0 = altezza di riga. Si riduce su righe strette.
} UITreeOptions;

/**
 * @brief Lista scorrevole a selezione singola.
 * @param id Identificatore stabile della vista.
 * @param font Font delle righe.
 * @param bounds Area della lista.
 * @param items Righe; con @p count 0 può essere NULL.
 * @param count Numero di righe.
 * @param selected Indice selezionato, letto e scritto; -1 = nessuno. Con @p count 0 viene azzerato a -1.
 * @return Cosa è cambiato in questo frame.
 */
UICollectionResult ui_list(const char *id,Font *font,UIRect bounds,
                            const UIListItem *items,int count,int *selected);

/**
 * @brief Albero scorrevole a selezione singola.
 *
 * Sinistra/Destra chiudono, aprono o spostano tra genitore e figlio. Solo i
 * rami aperti mostrano i discendenti.
 * @param id Identificatore stabile della vista.
 * @param font Font delle righe.
 * @param bounds Area dell'albero.
 * @param nodes Nodi in ordine anticipato; @c expanded viene aggiornato.
 * @param count Numero di nodi.
 * @param selected Indice selezionato, letto e scritto; -1 = nessuno.
 * @return Cosa è cambiato in questo frame.
 */
UICollectionResult ui_tree(const char *id,Font *font,UIRect bounds,
                            UITreeNode *nodes,int count,int *selected);

/**
 * @brief Come ui_tree(), con azioni sulle righe.
 * @param id Identificatore stabile della vista.
 * @param font Font delle righe.
 * @param bounds Area dell'albero.
 * @param nodes Nodi in ordine anticipato; @c expanded viene aggiornato.
 * @param count Numero di nodi.
 * @param selected Indice selezionato, letto e scritto; -1 = nessuno.
 * @param options Azioni delle righe; NULL equivale a ui_tree().
 * @return Cosa è cambiato; @c accessory_index indica l'azione attivata.
 */
UICollectionResult ui_tree_ex(const char *id,Font *font,UIRect bounds,
                               UITreeNode *nodes,int count,int *selected,
                               const UITreeOptions *options);

/** @brief Allineamento del testo in una colonna di ui_table(). */
typedef enum { UI_TABLE_ALIGN_LEFT, UI_TABLE_ALIGN_RIGHT } UITableAlign;

/** @brief Colonna di ui_table(). */
typedef struct {
  const char *label; ///< Intestazione.
  /** @{ Larghezza attuale (aggiornata quando l'utente la trascina) e minima
   *  (0 = 24 px). */
  float width, min_width;
  /** @} */
  UITableAlign align; ///< Allineamento delle celle.
  bool sortable;      ///< Un clic sull'intestazione cambia l'ordinamento.
} UITableColumn;

/** @brief Ordinamento richiesto dall'utente in ui_table(). */
typedef struct {
  int column;      ///< Colonna ordinata; -1 = nessuna.
  bool descending; ///< Ordine decrescente.
} UITableSort;

/**
 * @brief Restituisce il testo di una cella di ui_table().
 * @param user Puntatore passato a ui_table().
 * @param row Riga, nell'ordine di visualizzazione del chiamante.
 * @param column Colonna.
 * @param scratch Buffer in cui si può scrivere il testo.
 * @param scratch_size Dimensione di @p scratch in byte.
 * @return Una stringa del chiamante, oppure @p scratch dopo averlo riempito;
 *         NULL disegna una cella vuota. In prestito fino alla chiamata successiva.
 */
typedef const char *(*UITableCellFn)(void *user,int row,int column,
                                     char *scratch,size_t scratch_size);

/** @brief Risultato di ui_table(); gli indici valgono -1 se non applicabili. */
typedef struct {
  /** @{ Selezione cambiata; ordinamento richiesto (riordinare le righe);
   *  una colonna è stata ridimensionata (salvare le larghezze). */
  bool selection_changed,sort_changed,column_resized;
  /** @} */
  /** @{ Riga attivata con Invio o Spazio; riga cliccata. */
  int activated_index,clicked_index;
  /** @} */
} UITableResult;

/** @brief Numero massimo di colonne di ui_table(). */
#define UI_TABLE_MAX_COLUMNS 32
/** @brief Numero massimo di righe di ui_table(). */
#define UI_TABLE_MAX_ROWS 1000000

/**
 * @brief Tabella con colonne ordinabili e ridimensionabili.
 *
 * Le celle vengono chieste a @p cell solo per le righe visibili, quindi una
 * tabella grande costa quanto la sua parte a schermo. La tabella non riordina
 * mai i dati: un clic su un'intestazione ordinabile aggiorna solo @p sort
 * (stessa colonna = inverte, altra colonna = crescente) e imposta
 * @c sort_changed; il chiamante riordina e rimappa @p selected. Trascinare il
 * bordo destro di un'intestazione cambia @c columns[i].width. L'ultima colonna
 * occupa lo spazio rimasto; le colonne oltre il bordo destro vengono tagliate.
 * Su/Giù/PagSu/PagGiù/Home/Fine selezionano, Invio/Spazio attivano.
 * @param id Identificatore stabile.
 * @param font Font di celle e intestazioni.
 * @param bounds Area della tabella, intestazione compresa.
 * @param columns Colonne; le larghezze vengono aggiornate.
 * @param column_count Numero di colonne, 1..#UI_TABLE_MAX_COLUMNS.
 * @param row_count Numero di righe, 0..#UI_TABLE_MAX_ROWS.
 * @param cell Funzione che fornisce il testo delle celle.
 * @param user Puntatore passato a @p cell.
 * @param selected Riga selezionata, letta e scritta; -1 = nessuna.
 * @param sort Ordinamento, letto e scritto; NULL disabilita l'ordinamento.
 * @return Cosa è cambiato in questo frame.
 * @note Input non valido segnala UI_ERROR_ARGUMENT con UI_OPERATION_TABLE e non disegna nulla.
 */
UITableResult ui_table(const char *id,Font *font,UIRect bounds,
                       UITableColumn *columns,int column_count,
                       int row_count,UITableCellFn cell,void *user,
                       int *selected,UITableSort *sort);

/** @brief Scheda di ui_tabs(). */
typedef struct {
  const char *label; ///< Titolo, troncato con "..." se non entra.
  bool disabled;     ///< Scheda non selezionabile.
} UITab;

/**
 * @brief Barra di schede di uguale larghezza.
 *
 * Il chiamante disegna solo la pagina della scheda selezionata. Una fermata di
 * Tab; frecce, Home e Fine scelgono tra le schede abilitate.
 * @param id Identificatore stabile.
 * @param font Font dei titoli.
 * @param bounds Area della barra.
 * @param tabs Schede.
 * @param count Numero di schede, al massimo 64.
 * @param selected Scheda selezionata, letta e scritta. Un valore non valido
 *        seleziona la prima abilitata; se sono tutte disabilitate diventa -1.
 * @return true nel frame in cui la selezione cambia.
 */
bool ui_tabs(const char *id,Font *font,UIRect bounds,const UITab *tabs,int count,int *selected);

/** @} */

/** @addtogroup ui_layout
 *  @{ */

/** @brief Direzione di divisione di ui_splitter(). */
typedef enum {
  UI_SPLIT_COLUMNS, ///< Due colonne affiancate, maniglia verticale.
  UI_SPLIT_ROWS     ///< Due righe sovrapposte, maniglia orizzontale.
} UISplitAxis;

/**
 * @brief Divide un'area in due parti con una maniglia trascinabile.
 *
 * Si cambia trascinando la maniglia oppure, con il focus, con frecce, Home e
 * Fine. I rettangoli restituiti non installano clip. Se l'area è troppo piccola
 * i minimi si riducono in proporzione.
 * @param id Identificatore stabile.
 * @param bounds Area da dividere.
 * @param axis Colonne o righe.
 * @param thickness Spessore della maniglia.
 * @param min_first Dimensione minima della prima parte.
 * @param min_second Dimensione minima della seconda parte.
 * @param ratio Frazione in [0,1] dello spazio (maniglia esclusa) data alla prima
 *        parte, letta e scritta. NaN la inizializza a metà dell'intervallo ammesso.
 * @param first Riceve il rettangolo della prima parte.
 * @param second Riceve il rettangolo della seconda parte.
 * @return true se @p ratio è cambiato. Con argomenti non validi false e rettangoli a zero.
 */
bool ui_splitter(const char *id,UIRect bounds,UISplitAxis axis,float thickness,
                 float min_first,float min_second,float *ratio,UIRect *first,UIRect *second);

/** @} */

/** @addtogroup ui_theme
 *  @{ */

/**
 * @brief Converte un colore esadecimale sRGB nello spazio lineare.
 * @param rgb Colore come 0xRRGGBB.
 * @return Il colore lineare, quello che si aspetta una swapchain sRGB.
 */
UIColor ui_color_srgb(uint32_t rgb);

/** @brief Tema scuro predefinito. @return Il tema. */
UITheme ui_theme_dark(void);
/** @brief Tema chiaro. @return Il tema. */
UITheme ui_theme_light(void);
/** @brief Tema scuro dai toni caldi. @return Il tema. */
UITheme ui_theme_warm(void);

/**
 * @brief Imposta il tema del contesto corrente.
 * @param theme Tema copiato; vale dal widget successivo.
 * @note ui_context_reset() ripristina il tema predefinito.
 */
void ui_set_theme(UITheme theme);

/** @brief Tema del contesto corrente. @return Una copia del tema. */
UITheme ui_get_theme(void);

/** @} */

/** @defgroup ui_frame Frame e input
 *  @brief Inizio e fine del frame, input esplicito, stato del puntatore.
 *  @{ */

/**
 * @brief Input di un frame, consegnato dal chiamante a ui_begin_frame_input().
 *
 * Coordinate e canvas sono nella stessa unità logica. Nessun polling: il
 * chiamante consegna un solo batch per frame, che la UI copia e non modifica.
 */
typedef struct {
  /** @{ Dimensioni del canvas; finite e positive. */
  float width, height;
  /** @} */
  /** @{ Posizione del puntatore. */
  float mouse_x, mouse_y;
  /** @} */
  float delta_time;   ///< Secondi dal frame precedente (animazioni, tooltip, notifiche).
  float scroll_delta; ///< Rotella in questo frame; positivo = verso l'alto.
  bool mouse_down;    ///< Pulsante principale premuto.
  /** Finestra senza focus: annulla pressioni, trascinamenti e modifiche,
   *  chiude i dropdown e ignora puntatore, rotella e tasti del batch. */
  bool focus_lost;
  bool debug_keys_down;          ///< Tasti di debug premuti (solo diagnostica).
  const InputKeyEvent *events;   ///< Eventi da tastiera del frame; NULL con @c event_count 0.
  size_t event_count;            ///< Numero di eventi.
} UIFrameInput;

/**
 * @brief Apre un frame con input esplicito, senza GraphicsApp.
 * @param input Input del frame.
 * @return false se manca il contesto, un frame è già aperto, l'input non è
 *         valido (numeri non finiti, troppi eventi) o manca memoria; in tal
 *         caso il contesto non cambia.
 * @see ui_begin_frame_input_status() per sapere il motivo, ui_end_frame().
 */
bool ui_begin_frame_input(const UIFrameInput *input);

/**
 * @brief Come ui_begin_frame_input(), con il motivo dell'eventuale rifiuto.
 * @param input Input del frame.
 * @return UI_ERROR_NONE se il frame è aperto; STATE senza contesto o con un
 *         frame già aperto; ARGUMENT per input non valido; LIMIT per troppi
 *         eventi; MEMORY se la riserva di memoria fallisce. Con un errore
 *         contesto, diagnostica e input restano invariati.
 */
UIErrorCode ui_begin_frame_input_status(const UIFrameInput *input);

/**
 * @brief Id del widget con il focus da tastiera.
 * @return L'id, oppure una stringa vuota. In prestito dal contesto, valido
 *         finché il focus non cambia o il contesto non viene azzerato o distrutto.
 */
const char *ui_keyboard_focus_id(void);

/**
 * @brief Chiude il frame: disegna i tooltip in sospeso e aggiorna lo stato di input.
 */
void ui_end_frame(void);

/**
 * @brief Callback di feedback (suoni, vibrazione) per gli eventi dell'interfaccia.
 * @param what @c "focus" quando il puntatore entra su un widget, @c "confirm" dopo una pressione su un widget.
 * @param user Puntatore passato a ui_set_feedback().
 */
typedef void (*UIFeedbackFn)(const char *what, void *user);

/**
 * @brief Imposta la callback di feedback del contesto corrente.
 * @param fn Callback, oppure NULL per disattivarla.
 * @param user Puntatore passato alla callback.
 */
void ui_set_feedback(UIFeedbackFn fn, void *user);

/** @brief Posizione del puntatore nel frame corrente. @return Coordinate in pixel virtuali. */
Vec2 ui_mouse_position(void);
/** @brief Stato del pulsante principale nel frame corrente. @return true se premuto. */
bool ui_mouse_down(void);
/**
 * @brief Numero progressivo del frame UI.
 * @return Un valore che cambia a ogni frame: utile per stati "validi solo in
 *         questo frame" senza un flag da azzerare.
 */
unsigned long long ui_frame_serial_hint(void);
/**
 * @brief Sostituisce la rotella del frame corrente e la rende di nuovo disponibile.
 * @param delta Scorrimento; un valore non finito diventa 0.
 */
void ui_set_scroll_delta(float delta);
/** @brief Rotella non ancora consumata nel frame. @return Lo scorrimento, oppure 0 se già consumato. */
float ui_scroll_delta(void);
/**
 * @brief Consuma la rotella del frame, così le aree successive non scorrono.
 * @return true se c'era uno scorrimento da consumare.
 */
bool ui_consume_scroll_delta(void);

/** @} */

/** @defgroup ui_notifications Notifiche
 *  @brief Messaggi temporanei ("toast") nell'angolo dello schermo.
 *  @{ */

/** @brief Tipo di notifica, che ne determina il colore. */
typedef enum {
  UI_TOAST_INFO,    ///< Informazione.
  UI_TOAST_SUCCESS, ///< Operazione riuscita.
  UI_TOAST_WARNING, ///< Avviso.
  UI_TOAST_ERROR,   ///< Errore.
} UIToastKind;

/**
 * @brief Mostra una notifica per circa 3 secondi.
 *
 * Un messaggio identico a uno già visibile ne rinnova la durata invece di
 * duplicarlo.
 * @param kind Tipo di notifica.
 * @param message Testo, copiato; NULL o vuoto non fa nulla.
 * @see ui_draw_notifications()
 */
void ui_notify(UIToastKind kind, const char *message);

/**
 * @brief Disegna le notifiche attive; chiamare una volta per frame, dopo il resto dell'interfaccia.
 * @param font Font del testo; NULL non disegna nulla.
 */
void ui_draw_notifications(Font *font);

/**
 * @brief Quota da cui partono le notifiche, per lasciarle sotto barre fisse.
 * @param y Quota in pixel virtuali; negativo = posizione predefinita.
 */
void ui_set_notification_top(float y);

/** @} */

/** @defgroup ui_ids Identificatori
 *  @brief Id stabili e composti gerarchicamente.
 *  @{ */

/** @brief Capacità di un id, terminatore compreso (gli id hanno al massimo 255 byte). */
#define UI_ID_CAPACITY UI_ERROR_ID_CAPACITY

/**
 * @brief Apre un ambito di id: i successivi ui_scoped_id() vengono prefissati con @p scope.
 *
 * Gli ambiti devono essere semantici (pannello, sezione, elemento), non
 * derivati dalla geometria.
 * @param scope Nome dell'ambito.
 * @return false se l'id risultante non è valido o la pila è piena; in tal caso
 *         la pila non cambia e non bisogna chiamare ui_pop_id().
 */
bool ui_push_id(const char *scope);

/** @brief Chiude l'ambito aperto dall'ultimo ui_push_id() riuscito. */
void ui_pop_id(void);

/**
 * @brief Compone @p local_id con gli ambiti aperti.
 * @param local_id Id locale.
 * @return L'id composto, oppure una stringa vuota se supera la capacità. La
 *         memoria viene riusata dopo 16 chiamate: copiare il risultato se serve più a lungo.
 */
const char *ui_scoped_id(const char *local_id);

/** @} */

/** @addtogroup ui_buttons
 *  @{ */

/**
 * @brief Pulsante il cui testo coincide con l'id.
 * @param id Identificatore stabile, mostrato anche come testo.
 * @param font Font del testo.
 * @param anchor Angolo del canvas da cui si misura la posizione.
 * @param margin Distanza dall'angolo (ignorata con ANCHOR_CENTER).
 * @param scale Dimensione del testo in pixel virtuali (per esempio 14 * scala UI).
 * @param offset_x Spostamento orizzontale aggiunto alla posizione d'ancoraggio.
 * @param offset_y Spostamento verticale aggiunto alla posizione d'ancoraggio.
 * @param style Stile; NULL = tema.
 * @return true nel frame in cui il pulsante viene attivato.
 * @see ui_button_labeled() per un testo diverso dall'id.
 */
bool ui_button_styled(const char *id, Font *font,
                      TextAnchor anchor, float margin, float scale,
                      float offset_x, float offset_y,
                      const UIButtonStyle *style);

/** @} */

/** @defgroup ui_values Valori numerici
 *  @brief Slider, campi numerici e valori trascinabili.
 *  @{ */

/**
 * @brief Slider orizzontale legato a @p value.
 * @param id Identificatore stabile.
 * @param font Font di etichetta e valore.
 * @param anchor Angolo del canvas da cui si misura la posizione.
 * @param margin Distanza dall'angolo.
 * @param scale Fattore di dimensione: 1 = dimensioni base. Moltiplicarlo per
 *        la scala UI se il pannello scala con essa; 1 per elementi a
 *        dimensione fissa come le modali.
 * @param offset_x Spostamento orizzontale.
 * @param offset_y Spostamento verticale.
 * @param width Larghezza della traccia.
 * @param value Valore, letto e scritto, limitato a [@p min, @p max].
 * @param min Limite inferiore.
 * @param max Limite superiore.
 * @param label Etichetta; può essere NULL.
 * @param out_drag_started Se non NULL, riceve true nel frame in cui inizia il
 *        trascinamento, prima che il valore cambi: il momento per un passo di annullamento.
 * @return true nel frame in cui il valore cambia.
 */
bool ui_slider(const char *id, Font *font, TextAnchor anchor,
              float margin, float scale, float offset_x, float offset_y,
              float width, float *value, float min, float max,
              const char *label, bool *out_drag_started);

/**
 * @brief Indica se uno slider è trascinato in questo momento.
 * @param id Lo stesso id passato a ui_slider() o ui_property_slider() (già composto, se lo era).
 * @return true durante il trascinamento; false se lo slider non esiste.
 */
bool ui_slider_is_dragging(const char *id);

/**
 * @brief Interpreta un numero decimale e lo limita all'intervallo.
 * @param text Testo, interamente numerico (spazi finali non ammessi).
 * @param min Limite inferiore, finito.
 * @param max Limite superiore, finito, non minore di @p min.
 * @param out_value Riceve il valore limitato.
 * @return false se il testo non è un numero finito o gli argomenti non sono validi.
 */
bool ui_parse_float_clamped(const char *text, float min, float max,
                            float *out_value);

/**
 * @brief Interpreta un intero in base 10 e lo limita all'intervallo.
 * @param text Testo, interamente numerico.
 * @param min Limite inferiore.
 * @param max Limite superiore, non minore di @p min.
 * @param out_value Riceve il valore limitato.
 * @return false se il testo non è un intero rappresentabile o gli argomenti non sono validi.
 */
bool ui_parse_int_clamped(const char *text, int min, int max,
                          int *out_value);

/**
 * @brief Campo numerico modificabile come testo.
 *
 * Un clic apre la modifica; Invio conferma e limita, Esc ripristina, un clic
 * fuori chiude senza confermare. Testo non valido colora il campo d'errore.
 * @param id Identificatore stabile.
 * @param font Font del testo.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param width Larghezza.
 * @param height Altezza.
 * @param scale Dimensione del testo in pixel virtuali.
 * @param value Valore, letto e scritto alla conferma.
 * @param min Limite inferiore, finito.
 * @param max Limite superiore, finito.
 * @return true nel frame in cui un nuovo valore viene confermato.
 * @see ui_drag_float() per un valore trascinabile.
 */
bool ui_float_field(const char *id, Font *font, float x, float y,
                    float width, float height, float scale, float *value,
                    float min, float max);

/** @brief Opzioni di ui_drag_float(); NULL equivale a velocità automatica e forma esatta. */
typedef struct {
  float speed;      ///< Incremento per pixel; 0 = (max-min)/400, al massimo 1.
  int decimals;     ///< Decimali del testo a riposo, 0..9; -1 = forma esatta più breve. Tutto zero significa 0 decimali.
  float text_scale; ///< Dimensione del testo; 0 = 14.
} UIDragFloatOptions;

/** @brief Risultato di ui_drag_float(). */
typedef struct {
  bool changed;      ///< Il valore è cambiato (trascinamento, frecce o testo confermato).
  bool drag_started; ///< Inizia un gesto (oltre 3 px); il valore non è ancora cambiato.
  bool drag_ended;   ///< Il gesto è terminato con il rilascio.
  bool editing;      ///< La modifica testuale è aperta.
} UIDragResult;

/**
 * @brief Valore che si cambia trascinando in orizzontale, o scrivendolo.
 *
 * Il trascinamento parte oltre 3 px, è calcolato dal valore alla pressione
 * (tornando indietro si ritrova il valore esatto) ed è limitato a
 * [@p min, @p max] anche fuori dal campo. Un clic senza movimento, Invio o un
 * carattere aprono la modifica testuale con le regole di ui_float_field(); un
 * carattere sostituisce il valore. Con il focus Sinistra/Destra cambiano di
 * @c speed*10 (Shift ×0,1, Ctrl ×10). L'input del frame non contiene lo stato
 * dei modificatori: per un trascinamento fine o rapido passare una @c speed
 * diversa mentre l'host vede il tasto premuto; il cambio a metà gesto prosegue
 * dal valore corrente senza salti.
 * @param id Identificatore stabile.
 * @param font Font del testo.
 * @param bounds Area del campo.
 * @param value Valore, letto e scritto; deve essere finito.
 * @param min Limite inferiore, finito.
 * @param max Limite superiore, finito, non minore di @p min.
 * @param options Opzioni; NULL = velocità automatica e forma esatta.
 * @return Cosa è successo in questo frame. Un gesto produce un solo
 *         @c drag_started e un solo @c drag_ended: registrare lì un passo di annullamento.
 * @note Input non valido segnala UI_ERROR_ARGUMENT con UI_OPERATION_DRAG_FLOAT e non disegna nulla.
 * @see @ref property_panel.c "Esempio", la guida docs/UI_DRAG_FLOAT.md.
 */
UIDragResult ui_drag_float(const char *id, Font *font, UIRect bounds, float *value,
                           float min, float max, const UIDragFloatOptions *options);

/** @} */

/** @defgroup ui_layout Layout e contenitori
 *  @brief Righe, sezioni, pannelli, aree scorrevoli, divisori e clip.
 *
 *  I layout non disegnano: calcolano posizioni. Gli ambiti (pannelli, aree
 *  scorrevoli, sezioni) si chiudono una volta, in ordine inverso di apertura,
 *  sullo stesso contesto e nello stesso frame.
 *  @{ */

/** @brief Colonna etichetta-valore per le righe ui_property_*(). */
typedef struct {
    /** @{ Bordo sinistro, quota iniziale e larghezza totale. */
    float x, y, width;
    /** @} */
    float cursor_y;    ///< Quota della prossima riga.
    float label_width; ///< Larghezza della colonna delle etichette (34% della larghezza, al massimo 180 × scala).
    float row_height;  ///< Altezza di una riga.
    float scale;       ///< Fattore di scala.
} UIPropertyLayout;

/** @brief Layout verticale a righe dentro un rettangolo. */
typedef struct {
    UIRect bounds;    ///< Area disponibile.
    float cursor_y;   ///< Quota della prossima riga.
    float indent;     ///< Rientro corrente.
    float row_height; ///< Altezza di riga.
    float spacing;    ///< Spazio tra righe.
    float scale;      ///< Fattore di scala.
} UILayout;

/** @brief Pannello aperto da ui_panel_begin(). */
typedef struct {
    /** @{ Area totale; area del contenuto (senza titolo e padding). */
    UIRect outer, content;
    /** @} */
    UILayout layout; ///< Layout del contenuto.
    /** @{ Ambito aperto; clip acquisito (se false saltare il contenuto). */
    bool open, clip_pushed;
    /** @} */
} UIPanel;

/** @brief Riga divisa in celle uguali, da ui_row_begin(). */
typedef struct {
    UIRect bounds; ///< Area della riga.
    /** @{ Numero di celle; prossima cella. */
    int count, index;
    /** @} */
    float spacing; ///< Spazio tra celle.
} UIRow;

/** @brief Sezione richiudibile aperta da ui_section_begin(). */
typedef struct {
    UILayout layout;  ///< Layout del contenuto, rientrato.
    UILayout *parent; ///< Layout che contiene la sezione.
    bool open;        ///< Sezione aperta: disegnare il contenuto solo se true.
} UISection;

/**
 * @brief Area scorrevole aperta da ui_scroll_begin().
 *
 * ui_scroll_end() è sicura anche dopo un clip fallito, e una seconda chiamata
 * sullo stesso oggetto non fa nulla. Non copiare uno scope attivo per chiuderlo due volte.
 */
typedef struct {
    UILayout layout;   ///< Layout del contenuto, già spostato dello scorrimento.
    UIRect viewport;   ///< Area visibile.
    /** @{ Scorrimento corrente e massimo. */
    float offset, max_scroll;
    /** @} */
    int state_index;   ///< Uso interno.
    bool nav_pushed;   ///< Uso interno.
    /** @{ Ambito aperto; clip acquisito (se false saltare il contenuto). */
    bool open, clip_pushed;
    /** @} */
} UIScrollScope;

/** @brief Diagnostica di un'area scorrevole, da ui_scroll_get_diagnostics(). */
typedef struct {
    const char *id;                   ///< Id dell'area.
    const char *scrollbar_drag_owner; ///< Area la cui barra è trascinata, o NULL.
    /** @{ Scorrimento corrente e massimo, altezza del contenuto e dell'area visibile. */
    float offset, max_scroll, content_height, viewport_height;
    /** @} */
    /** @{ Rotella consumata in questo frame; barra trascinata. */
    bool wheel_consumed, scrollbar_dragging;
    /** @} */
} UIScrollDiagnostics;

/**
 * @brief Inizia un layout a righe.
 * @param bounds Area disponibile.
 * @param scale Fattore di scala; non positivo = 1.
 * @return Il layout, con altezza di riga e spaziatura del tema.
 */
UILayout ui_layout_begin(UIRect bounds, float scale);
/** @brief Chiude un layout; presente per simmetria, non fa nulla. @param layout Layout. */
void ui_layout_end(UILayout *layout);
/**
 * @brief Riserva la prossima riga.
 * @param layout Layout.
 * @return La quota della riga; il cursore avanza di altezza più spaziatura.
 */
float ui_layout_next_row(UILayout *layout);
/**
 * @brief Aggiunge spazio verticale.
 * @param layout Layout.
 * @param amount Spazio a scala 1; valori non positivi vengono ignorati.
 */
void ui_layout_space(UILayout *layout, float amount);
/**
 * @brief Aumenta il rientro delle righe successive.
 * @param layout Layout.
 * @param amount Rientro a scala 1; negativo per ridurlo.
 */
void ui_layout_indent(UILayout *layout, float amount);
/**
 * @brief Inizia un layout figlio rientrato, che parte dal cursore del genitore.
 * @param parent Layout genitore.
 * @param indent Rientro a scala 1.
 * @return Il layout figlio; aggiornare @c parent->cursor_y alla fine se serve.
 */
UILayout ui_layout_begin_nested(UILayout *parent, float indent);
/** @brief Chiude un layout figlio; presente per simmetria, non fa nulla. @param layout Layout. */
void ui_layout_end_nested(UILayout *layout);
/**
 * @brief Riserva una riga del layout e la divide in celle di uguale larghezza.
 * @param layout Layout.
 * @param item_count Numero di celle, almeno 1.
 * @return La riga; chiedere le celle con ui_row_next().
 */
UIRow ui_row_begin(UILayout *layout, int item_count);
/**
 * @brief Restituisce la prossima cella della riga.
 * @param row Riga.
 * @return Il rettangolo della cella; vuoto oltre l'ultima.
 */
UIRect ui_row_next(UIRow *row);
/**
 * @brief Sezione richiudibile: un'intestazione cliccabile e un contenuto rientrato.
 *
 * Lo stato aperto/chiuso è conservato per id. Apre anche un ambito di id
 * (ui_push_id()) che ui_section_end() chiude.
 * @param layout Layout che contiene la sezione.
 * @param id Identificatore stabile.
 * @param title Testo dell'intestazione.
 * @param font Font dell'intestazione.
 * @return La sezione; disegnare il contenuto in @c layout solo se @c open.
 *         Chiamare sempre ui_section_end().
 */
UISection ui_section_begin(UILayout *layout, const char *id,
                           const char *title, Font *font);
/**
 * @brief Come ui_section_begin(), ma chiusa alla prima apparizione.
 *
 * Adatta a sezioni rare o avanzate; poi conserva la scelta dell'utente.
 * @param layout Layout che contiene la sezione.
 * @param id Identificatore stabile.
 * @param title Testo dell'intestazione.
 * @param font Font dell'intestazione.
 * @return La sezione.
 */
UISection ui_section_begin_collapsed(UILayout *layout, const char *id,
                                     const char *title, Font *font);
/**
 * @brief Chiude la sezione: avanza il layout genitore e chiude l'ambito di id.
 * @param section Sezione restituita da ui_section_begin().
 */
void ui_section_end(UISection *section);
/**
 * @brief Apre un'area scorrevole con rotella, barra e scorrimento automatico al focus.
 *
 * L'altezza del contenuto viene misurata da ui_scroll_end() dal cursore di
 * @c scope.layout e usata dal frame successivo.
 * @param id Identificatore stabile.
 * @param viewport Area visibile.
 * @param scale Fattore di scala.
 * @return Lo scope; se @c clip_pushed è false saltare il contenuto, ma chiamare comunque ui_scroll_end().
 */
UIScrollScope ui_scroll_begin(const char *id, UIRect viewport, float scale);
/**
 * @brief Chiude l'area scorrevole, misura il contenuto e disegna la barra.
 * @param scope Scope restituito da ui_scroll_begin(), con @c layout avanzato dal contenuto.
 */
void ui_scroll_end(UIScrollScope *scope);
/**
 * @brief Legge lo stato di un'area scorrevole.
 * @param id Id dell'area.
 * @param out Riceve la diagnostica.
 * @return false se l'area non esiste.
 */
bool ui_scroll_get_diagnostics(const char *id, UIScrollDiagnostics *out);
/**
 * @brief Disegna un pannello con titolo opzionale e apre un clip sul contenuto.
 *
 * Registra anche il pannello come regione di input, così il puntatore sopra
 * non arriva alla scena sottostante.
 * @param id Identificatore stabile.
 * @param title Titolo; NULL o vuoto = nessuna barra del titolo.
 * @param font Font del titolo.
 * @param bounds Area del pannello.
 * @param scale Fattore di scala; non positivo = 1.
 * @return Il pannello; se @c clip_pushed è false saltare il contenuto, ma chiamare comunque ui_panel_end().
 */
UIPanel ui_panel_begin(const char *id, const char *title,
                       Font *font, UIRect bounds, float scale);
/** @brief Chiude il pannello e il suo clip. @param panel Pannello da ui_panel_begin(). */
void ui_panel_end(UIPanel *panel);

/** @} */

/** @defgroup ui_properties Righe proprietà
 *  @brief Righe etichetta-valore per pannelli di proprietà.
 *
 *  Ogni ui_property_*() occupa una riga di un UIPropertyLayout: il layout
 *  decide colonne e avanzamento, il chiamante fornisce solo il significato.
 *  Gli id vengono composti con ui_scoped_id().
 *  @{ */

/**
 * @brief Inizia una colonna di righe proprietà.
 * @param x Bordo sinistro.
 * @param y Quota della prima riga.
 * @param width Larghezza totale.
 * @param scale Fattore di scala; non positivo = 1.
 * @return Il layout.
 */
UIPropertyLayout ui_property_layout_begin(float x, float y, float width,
                                          float scale);
/**
 * @brief Avanza un layout genitore fino alla fine delle righe proprietà.
 * @param parent Layout genitore.
 * @param layout Righe proprietà disegnate dentro di esso.
 */
void ui_property_layout_commit(UILayout *parent, const UIPropertyLayout *layout);
/**
 * @brief Riserva la prossima riga, per righe personalizzate.
 * @param layout Layout.
 * @return La quota della riga.
 */
float ui_property_layout_next_row(UIPropertyLayout *layout);
/**
 * @brief Aggiunge spazio verticale.
 * @param layout Layout.
 * @param amount Spazio a scala 1; valori non positivi vengono ignorati.
 */
void ui_property_layout_gap(UIPropertyLayout *layout, float amount);
/**
 * @brief Disegna un'etichetta nella colonna sinistra, troncata con "..." se non entra.
 * @param layout Layout.
 * @param font Font.
 * @param label Testo.
 * @param y Quota della riga (da ui_property_layout_next_row()).
 */
void ui_property_label(const UIPropertyLayout *layout,
                       Font *font, const char *label, float y);
/**
 * @brief Riga di sola lettura: etichetta e valore, troncato con "...". Nessuno stato, nessun id.
 * @param layout Layout.
 * @param font Font.
 * @param label Etichetta.
 * @param value Valore mostrato.
 */
void ui_property_value(UIPropertyLayout *layout, Font *font,
                       const char *label, const char *value);
/**
 * @brief Nota a tutta larghezza in testo secondario, troncata. Nessuno stato, nessun id.
 * @param layout Layout.
 * @param font Font.
 * @param text Testo.
 */
void ui_property_note(UIPropertyLayout *layout, Font *font,
                      const char *text);
/**
 * @brief Riga con ui_float_field().
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param value Valore, letto e scritto alla conferma.
 * @param min Limite inferiore.
 * @param max Limite superiore.
 * @return true nel frame in cui un nuovo valore viene confermato.
 */
bool ui_property_float(UIPropertyLayout *layout, const char *id,
                       Font *font, const char *label, float *value,
                       float min, float max);
/**
 * @brief Riga con ui_drag_float().
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param value Valore, letto e scritto.
 * @param min Limite inferiore.
 * @param max Limite superiore.
 * @param options Opzioni; NULL ammesso. Con @c text_scale 0 il testo segue la scala del layout.
 * @return Come ui_drag_float().
 */
UIDragResult ui_property_drag_float(UIPropertyLayout *layout, const char *id,
                                   Font *font, const char *label, float *value,
                                   float min, float max,
                                   const UIDragFloatOptions *options);
/**
 * @brief Riga con un campo intero.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param value Valore, letto e scritto alla conferma.
 * @param min Limite inferiore.
 * @param max Limite superiore.
 * @return true nel frame in cui un nuovo valore viene confermato.
 */
bool ui_property_int(UIPropertyLayout *layout, const char *id,
                     Font *font, const char *label, int *value, int min, int max);
/**
 * @brief Riga con due campi numerici affiancati (x e y).
 * @param layout Layout.
 * @param id Identificatore locale; il secondo campo usa @p id + "/y".
 * @param font Font.
 * @param label Etichetta.
 * @param value Vettore, letto e scritto.
 * @param min Limite inferiore di entrambe le componenti.
 * @param max Limite superiore di entrambe le componenti.
 * @return true se una delle componenti cambia.
 */
bool ui_property_vec2(UIPropertyLayout *layout, const char *id,
                      Font *font, const char *label, Vec2 *value,
                      float min, float max);
/**
 * @brief Riga con ui_slider().
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param value Valore, letto e scritto.
 * @param min Limite inferiore.
 * @param max Limite superiore.
 * @param out_drag_started Come in ui_slider(); può essere NULL.
 * @return true nel frame in cui il valore cambia.
 */
bool ui_property_slider(UIPropertyLayout *layout, const char *id,
                        Font *font, const char *label, float *value,
                        float min, float max, bool *out_drag_started);
/**
 * @brief Selettore di colore RGB in linea: preset, canali sRGB 0..255, esadecimale e anteprima.
 *
 * Le modifiche quantizzano a 8 bit sRGB; un colore non modificato conserva la
 * precisione completa. Usa sei righe. Nessuna allocazione per lo stato.
 * @param layout Layout.
 * @param id Identificatore locale; gli id interni sono composti sotto di esso.
 * @param font Font.
 * @param label Etichetta.
 * @param color Colore lineare, letto e scritto; componenti non valide vengono riportate in [0,1].
 * @return true se il colore cambia.
 */
bool ui_property_color(UIPropertyLayout *layout,const char *id,Font *font,
                       const char *label,UIColor *color);

/** @brief Modalità dei selettori di colore. */
typedef enum {
  UI_COLOR_RGB, ///< Canali R, G, B.
  UI_COLOR_HSV  ///< Area SV, gradiente della tinta e campi H, S, V.
} UIColorPickerMode;
/** @brief Opzioni dei selettori di colore; NULL = RGB con canali esatti. */
typedef struct {
  bool integer_channels;  ///< Mostra i canali a riposo come interi (solo presentazione).
  UIColorPickerMode mode; ///< RGB oppure HSV.
} UIColorPickerOptions;
/** @brief Colore lineare con alfa non premoltiplicato. */
typedef struct {
  /** @{ Componenti lineari e opacità, in [0,1]. */
  float r,g,b,a;
  /** @} */
} UIColorRGBA;
/** @brief Colore HSV su canali sRGB. */
typedef struct {
  float h; ///< Tinta in gradi, [0,360).
  /** @{ Saturazione e valore, in [0,1]. */
  float s,v;
  /** @} */
} UIColorHSV;
/**
 * @brief Converte un colore lineare in HSV.
 * @param color Colore; componenti fuori da [0,1] o non finite vengono normalizzate.
 * @return Il colore in HSV.
 */
UIColorHSV ui_color_to_hsv(UIColor color);
/**
 * @brief Converte un colore HSV in lineare.
 * @param hsv Colore; la tinta ricomincia ogni 360 gradi.
 * @return Il colore lineare.
 */
UIColor ui_color_from_hsv(UIColorHSV hsv);
/**
 * @brief Selettore di colore con alfa, anteprima a scacchiera ed esadecimale.
 *
 * Modificare l'alfa conserva esattamente l'RGB e viceversa. Solo SDR.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param color Colore, letto e scritto.
 * @param options Opzioni; NULL ammesso.
 * @param out_drag_started Se non NULL, true nel primo frame di un trascinamento
 *        (area SV, H/S/V, alfa); utile per l'annullamento.
 * @return true se il colore cambia.
 */
bool ui_property_color_rgba(UIPropertyLayout *layout,const char *id,Font *font,
                            const char *label,UIColorRGBA *color,
                            const UIColorPickerOptions *options,bool *out_drag_started);
/**
 * @brief Come ui_property_color(), con opzioni e segnale di trascinamento.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param color Colore, letto e scritto.
 * @param options Opzioni, lette durante la chiamata; NULL = ui_property_color().
 * @param out_drag_started Se non NULL, impostato a false a ogni chiamata e a
 *        true solo nel primo frame di un trascinamento di uno slider, anche se
 *        il valore non cambia. Clic sui preset, testo e tastiera non sono
 *        trascinamenti. Per l'annullamento salvare @p color prima della chiamata.
 * @return true se il colore cambia.
 */
bool ui_property_color_ex(UIPropertyLayout *layout,const char *id,Font *font,
                          const char *label,UIColor *color,
                          const UIColorPickerOptions *options,bool *out_drag_started);
/**
 * @brief Riga con un interruttore.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param value Stato, letto e scritto.
 * @return true nel frame in cui lo stato cambia.
 */
bool ui_property_toggle(UIPropertyLayout *layout, const char *id,
                        Font *font, const char *label, bool *value);
/**
 * @brief Riga con una casella di spunta.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param value Stato, letto e scritto.
 * @return true nel frame in cui lo stato cambia.
 */
bool ui_property_checkbox(UIPropertyLayout *layout, const char *id,
                          Font *font, const char *label, bool *value);
/**
 * @brief Riga con un menu a tendina.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param options Testi delle voci.
 * @param option_count Numero di voci.
 * @param selected Voce selezionata, letta e scritta.
 * @return true nel frame in cui la selezione cambia.
 * @see ui_dropdown()
 */
bool ui_property_dropdown(UIPropertyLayout *layout, const char *id,
                          Font *font, const char *label,
                          const char *const *options, int option_count,
                          int *selected);
/**
 * @brief Riga con un campo di testo.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param buffer Testo UTF-8 terminato da NUL, modificato in place.
 * @param buffer_size Capacità di @p buffer in byte, NUL compreso.
 * @return true nel frame in cui l'utente conferma con Invio.
 * @see ui_text_input()
 */
bool ui_property_text(UIPropertyLayout *layout, const char *id,
                      Font *font, const char *label, char *buffer,
                      size_t buffer_size);
/**
 * @brief Riga con un pulsante a tutta larghezza.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Testo del pulsante.
 * @param danger Colori da azione distruttiva.
 * @return true nel frame in cui il pulsante viene attivato.
 */
bool ui_property_action(UIPropertyLayout *layout, const char *id,
                        Font *font, const char *label, bool danger);
/**
 * @brief Riga con più pulsanti di uguale larghezza.
 * @param layout Layout.
 * @param id Identificatore locale; il pulsante i usa @p id + "/i".
 * @param font Font.
 * @param labels Testi dei pulsanti.
 * @param count Numero di pulsanti; oltre 31 i successivi non vengono considerati.
 * @return Maschera dei pulsanti attivati: il bit i vale 1 se il pulsante i è stato premuto.
 */
unsigned ui_property_action_row(UIPropertyLayout *layout,
                                const char *id, Font *font,
                                const char *const *labels, int count);
/**
 * @brief Riga di sola lettura con il percorso di un asset e un pulsante "...".
 *
 * Il percorso è mostrato troncato a sinistra; vuoto mostra "Nessun asset". Il
 * chiamante apre il proprio selettore (per esempio ui_file_picker_open()).
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param path Percorso mostrato.
 * @param path_size Capacità di @p path.
 * @param out_browse Se non NULL, riceve lo stesso valore restituito.
 * @return true se l'utente ha cliccato il campo o "...": è il momento di aprire il selettore.
 */
bool ui_property_asset(UIPropertyLayout *layout, const char *id,
                       Font *font, const char *label, char *path,
                       size_t path_size, bool *out_browse);

/** @} */

/* Optional filesystem picker; declarations retained through this include. */
#include "ui/file_picker.h"

/** @defgroup ui_capture Cattura dell'input
 *  @brief Sapere se la UI sta usando puntatore o tastiera, per non passarli alla scena.
 *  @{ */

/** @brief Il puntatore è sopra un widget in questo frame. @return true se sì. */
bool ui_any_hover(void);
/** @brief Un campo di testo ha il focus di modifica. @return true se sì. */
bool ui_any_text_input_focused(void);
/** @brief Un widget sta trattenendo il puntatore (pressione o trascinamento). @return true se sì. */
bool ui_has_pointer_capture(void);
/**
 * @brief La UI possiede la tastiera: modifica in corso, overlay aperti o navigazione esplicita.
 *
 * Il focus lasciato da un clic, o dopo Invio/Esc in un campo, non conta.
 * @return true se le scorciatoie dell'applicazione vanno sospese.
 */
bool ui_has_keyboard_capture(void);
/**
 * @brief Un overlay persistente possiede l'input: modifica di testo, dropdown, modale o menu contestuale.
 * @return true se sì.
 */
bool ui_has_input_capture(void);
/**
 * @brief Un overlay esclusivo è aperto: modale, file picker o menu.
 *
 * Campi, slider e dropdown non sono esclusivi: le scorciatoie globali possono
 * chiuderne il focus e continuare.
 * @return true se sì.
 */
bool ui_has_blocking_overlay(void);

/** @brief Una modale aperta blocca il puntatore per i widget disegnati ora. @return true se sì. */
bool ui_pointer_blocked_by_modal(void);
/** @brief Rilascia pressioni, trascinamenti e focus di modifica (per esempio quando la finestra perde il mouse). */
void ui_release_input_capture(void);

/** @brief Diagnostica dell'input, da ui_get_input_diagnostics(). Le stringhe sono in prestito fino al frame successivo. */
typedef struct {
  /** @{ Posizione del puntatore. */
  float mouse_x, mouse_y;
  /** @} */
  /** @{ Pulsante premuto; premuto in questo frame; rilasciato in questo frame. */
  bool mouse_down, mouse_pressed, mouse_released;
  /** @} */
  /** @{ Cattura di puntatore, di tastiera, di qualunque tipo. */
  bool pointer_capture, keyboard_capture, any_capture;
  /** @} */
  /** @{ Esc premuto; Esc consumato dalla UI. */
  bool escape_pressed, escape_consumed;
  /** @} */
  bool file_picker_open; ///< Il file picker è aperto.
  /** @{ Profondità del menu aperto; numero di regioni di input. */
  int menu_depth, input_region_count;
  /** @} */
  const char *hovered_widget_id;    ///< Widget sotto il puntatore.
  const char *active_widget_id;     ///< Widget premuto o trascinato.
  const char *focused_widget_id;    ///< Widget con il focus.
  const char *active_modal_id;      ///< Modale in primo piano.
  const char *file_picker_id;       ///< File picker aperto.
  const char *open_dropdown_id;     ///< Dropdown aperto.
  const char *scrollbar_drag_owner; ///< Area la cui barra è trascinata.
  const char *scroll_consumer;      ///< Area che ha consumato la rotella.
  const char *pointer_region_owner; ///< Regione di input sotto il puntatore.
  const char *highest_priority_owner; ///< Proprietario con priorità più alta.
} UIInputDiagnostics;

/**
 * @brief Legge lo stato dell'input.
 * @param out Riceve la diagnostica.
 * @return false senza contesto o con @p out NULL.
 */
bool ui_get_input_diagnostics(UIInputDiagnostics *out);
/** @brief Traccia di debug degli eventi; attiva solo in build DEBUG con UI_INPUT_DEBUG=1. */
void ui_debug_log_input_events(void);

/**
 * @brief Azzera le regioni di input del frame.
 *
 * Le regioni registrano in anticipo le superfici UI persistenti (pannelli,
 * barre), così l'input della scena può essere filtrato prima di disegnare la UI.
 */
void ui_input_regions_begin(void);
/**
 * @brief Registra una regione di input per il frame.
 * @param id Identificatore della regione.
 * @param rect Area; dimensioni finite e positive.
 * @return false con argomenti non validi o troppe regioni.
 */
bool ui_input_region_register(const char *id, UIRect rect);
/**
 * @brief Indica se un punto cade in una regione registrata.
 * @param x Coordinata orizzontale.
 * @param y Coordinata verticale.
 * @return true se il punto appartiene alla UI.
 */
bool ui_input_region_contains(float x, float y);
/** @brief Numero di regioni registrate. @return Il numero. */
int ui_input_region_count(void);
/**
 * @brief Restituisce una regione registrata.
 * @param index Indice, 0..ui_input_region_count()-1.
 * @param out_id Se non NULL, riceve l'id della regione.
 * @return Il rettangolo, oppure NULL fuori intervallo.
 */
const UIRect *ui_input_region_at(int index, const char **out_id);

/** @} */

/** @addtogroup ui_layout
 *  @{ */

/**
 * @brief Limita disegno e input dei widget successivi a un rettangolo (annidabile).
 *
 * I popup differiti vengono disegnati dopo la chiusura dei clip, quindi
 * restano visibili sopra al contenuto.
 * @param rect Area; dimensioni finite e positive.
 * @return false con area non valida o pila piena (128): non chiamare ui_clip_pop().
 */
bool ui_clip_push(UIRect rect);
/** @brief Chiude l'ultimo clip. @return false se la pila è vuota. */
bool ui_clip_pop(void);
/** @brief Numero di clip aperti. @return La profondità. */
int ui_clip_depth(void);

/** @} */

/** @defgroup ui_text Testo ed etichette
 *  @brief Campi di testo, editor multilinea e formattazione delle etichette.
 *  @{ */

/**
 * @brief Converte in "Sentence case" le etichette tutte maiuscole dei widget.
 *
 * Le etichette con maiuscole e minuscole restano invariate, così come i buffer
 * dei campi di testo. Vale per il contesto corrente; il reset la disattiva.
 * @param enabled true per attivare.
 */
void ui_set_sentence_case(bool enabled);
/**
 * @brief Parole ASCII da lasciare invariate durante la conversione (per esempio sigle).
 *
 * Il confronto è esatto e distingue le maiuscole. L'array e le stringhe sono in
 * prestito: tenerli vivi e invariati finché non vengono sostituiti o il
 * contesto viene azzerato. Non attiva la conversione.
 * @param words Parole; può essere NULL con @p count 0.
 * @param count Numero di parole; 0 svuota l'elenco.
 * @return false con voci non valide; l'elenco precedente resta.
 */
bool ui_set_sentence_case_exceptions(const char *const *words, size_t count);
/**
 * @brief Applica la stessa formattazione delle etichette dei widget.
 * @param in Testo originale.
 * @param out Buffer di destinazione.
 * @param out_size Capacità di @p out; copia UTF-8 troncata in modo sicuro.
 */
void ui_humanize_label(const char *in, char *out, size_t out_size);

/** @} */

/** @addtogroup ui_buttons
 *  @{ */

/**
 * @brief Pulsante con id stabile e testo libero.
 *
 * La posizione è l'angolo @p anchor del canvas, a distanza @p margin, più
 * (@p offset_x, @p offset_y); per una posizione assoluta usare
 * ANCHOR_TOP_LEFT, margin 0 e le coordinate come offset. Un pulsante che
 * uscirebbe dal bordo destro viene riportato dentro.
 * @param id Identificatore stabile dello stato.
 * @param label Testo mostrato; può cambiare a ogni frame.
 * @param font Font del testo.
 * @param anchor Angolo di riferimento.
 * @param margin Distanza dall'angolo (ignorata con ANCHOR_CENTER).
 * @param scale Dimensione del testo in pixel virtuali.
 * @param offset_x Spostamento orizzontale.
 * @param offset_y Spostamento verticale.
 * @param style Stile; NULL = tema.
 * @return true nel frame in cui il pulsante viene attivato (clic, Invio o Spazio).
 * @see @ref hello_box.c "Esempio"
 */
bool ui_button_labeled(const char *id, const char *label, Font *font,
                       TextAnchor anchor, float margin, float scale,
                       float offset_x, float offset_y, const UIButtonStyle *style);

/**
 * @brief Altezza che avrà un pulsante, calcolata con la stessa formula del disegno.
 *
 * Utile per dimensionare sfondi attorno a gruppi di pulsanti.
 * @param font Font.
 * @param scale Dimensione del testo.
 * @param style Stile; NULL = tema.
 * @return L'altezza in pixel virtuali.
 */
float ui_button_height(Font *font, float scale, const UIButtonStyle *style);

/**
 * @brief Casella di spunta in posizione assoluta.
 * @param id Identificatore stabile.
 * @param label Testo accanto alla casella.
 * @param font Font.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param scale Dimensione del testo in pixel virtuali (per esempio 14); anche
 *        la casella si dimensiona su di essa.
 * @param value Stato, letto e scritto.
 * @return true nel frame in cui lo stato cambia.
 */
bool ui_checkbox(const char *id, const char *label, Font *font,
                 float x, float y, float scale, bool *value);
/**
 * @brief Interruttore on/off in posizione assoluta.
 * @param id Identificatore stabile.
 * @param label Testo; vuoto = solo interruttore.
 * @param font Font.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param scale Fattore di scala: 1 = dimensioni base (testo 14).
 * @param width Larghezza disponibile.
 * @param value Stato, letto e scritto.
 * @return true nel frame in cui lo stato cambia.
 */
bool ui_toggle(const char *id, const char *label, Font *font,
               float x, float y, float scale, float width, bool *value);

/** @} */

/** @addtogroup ui_text
 *  @{ */

/**
 * @brief Campo di testo su una riga.
 *
 * Un clic dentro apre la modifica, un clic fuori la chiude senza confermare.
 * Il testo viene modificato in place carattere per carattere. Invio conferma,
 * Esc chiude. Shift+frecce/Home/Fine selezionano, Ctrl+A seleziona tutto,
 * Ctrl+C/X/V usano la UIClipboard, Ctrl+Z/Y annullano e ripristinano (16 passi).
 * Se il chiamante cambia il testo tra un frame e l'altro il cursore viene
 * riallineato e la cronologia scartata.
 * @param id Identificatore stabile.
 * @param font Font.
 * @param anchor Angolo di riferimento, come ui_button_labeled().
 * @param margin Distanza dall'angolo.
 * @param scale Dimensione del testo.
 * @param offset_x Spostamento orizzontale.
 * @param offset_y Spostamento verticale.
 * @param width Larghezza del campo.
 * @param buffer Testo UTF-8 terminato da NUL, già inizializzato (anche vuoto).
 *        Testo non valido o senza terminatore viene ignorato.
 * @param buffer_size Capacità in byte, NUL compreso. Un carattere non viene mai scritto a metà.
 * @param style Stile; NULL = tema.
 * @return true solo nel frame in cui l'utente preme Invio.
 */
bool ui_text_input(const char *id, Font *font, TextAnchor anchor,
                   float margin, float scale, float offset_x, float offset_y,
                   float width, char *buffer, int buffer_size,
                   const UIButtonStyle *style);

/** @brief Opzioni di ui_text_input_ex(); in prestito per la chiamata. */
typedef struct {
  /** Suggerimento in colore secondario quando il campo è vuoto. Non entra mai
   *  nel buffer, nella cronologia o nella clipboard. */
  const char *placeholder;
  const UIButtonStyle *style; ///< Stile; NULL = tema.
} UITextInputOptions;
/**
 * @brief Come ui_text_input(), con opzioni.
 * @param id Identificatore stabile.
 * @param font Font.
 * @param anchor Angolo di riferimento.
 * @param margin Distanza dall'angolo.
 * @param scale Dimensione del testo.
 * @param x Spostamento orizzontale.
 * @param y Spostamento verticale.
 * @param width Larghezza del campo.
 * @param buffer Testo UTF-8 terminato da NUL.
 * @param capacity Capacità in byte, NUL compreso.
 * @param options Opzioni; NULL = ui_text_input().
 * @return true solo nel frame in cui l'utente preme Invio.
 */
bool ui_text_input_ex(const char *id,Font *font,TextAnchor anchor,
                      float margin,float scale,float x,float y,float width,
                      char *buffer,int capacity,const UITextInputOptions *options);

/** @brief Capacità massima del buffer di ui_text_editor(), NUL compreso. */
#define UI_TEXT_EDITOR_MAX_CAPACITY 32768
/** @brief Opzioni di ui_text_editor(); tutti zero = scala del tema, modificabile, senza numeri di riga. */
typedef struct {
    float scale;        ///< Dimensione del testo; 0 = tema.
    /** @{ Mostra i numeri di riga; impedisce le modifiche. */
    bool line_numbers, read_only;
    /** @} */
    /** @{ Riga da portare in vista (impulso: rimettere a 0 dal frame
     *  successivo) e riga da evidenziare; da 1, 0 = nessuna. */
    int reveal_line, highlight_line;
    /** @} */
} UITextEditorOptions;
/** @brief Stato di ui_text_editor() dopo il frame. */
typedef struct {
    /** @{ Testo cambiato; editor con il focus; Ctrl+S premuto. */
    bool changed, focused, save_requested;
    /** @} */
    /** @{ Cursore e ancora della selezione in byte UTF-8; riga e colonna
     *  da 1 in caratteri Unicode; numero di righe. */
    int caret, selection_anchor, line, column, line_count;
    /** @} */
} UITextEditorResult;
/**
 * @brief Editor di testo multilinea, senza a capo automatico.
 *
 * Invio inserisce un a capo, Tab un carattere di tabulazione (tabulazioni ogni
 * 4 spazi), Shift+Tab sposta il focus, Esc chiude la modifica conservando il
 * testo. Condivide focus e cattura con ui_text_input().
 * @param id Identificatore stabile.
 * @param font Font (monospazio consigliato).
 * @param bounds Area dell'editor.
 * @param buffer Testo UTF-8 con a capo LF, terminato da NUL.
 * @param capacity Capacità in byte, NUL compreso, 1..#UI_TEXT_EDITOR_MAX_CAPACITY.
 * @param options Opzioni; NULL ammesso.
 * @return Lo stato dell'editor.
 * @see docs/UI_TEXT_EDITOR.md
 */
UITextEditorResult ui_text_editor(const char *id,Font *font,UIRect bounds,
                                  char *buffer,int capacity,const UITextEditorOptions *options);

/**
 * @brief Indica se il campo di testo ha il focus di modifica.
 *
 * Utile per sospendere le scorciatoie da tastiera dell'applicazione mentre
 * l'utente scrive.
 * @param id Id del campo.
 * @return true durante la modifica.
 */
bool ui_text_input_is_focused(const char *id);

/**
 * @brief Apre la modifica del campo da codice, come un clic (per esempio da un pulsante "Rinomina").
 * @param id Id del campo.
 */
void ui_text_input_focus(const char *id);

/** @} */

/** @defgroup ui_overlays Dropdown e modali
 *  @brief Liste a tendina e finestre modali, disegnate sopra al resto.
 *  @{ */

/**
 * @brief Menu a tendina.
 *
 * Il pulsante chiuso viene disegnato subito; la lista aperta viene disegnata da
 * ui_draw_dropdown_popups() sopra a tutti i controlli. Un clic apre o chiude,
 * un clic su una voce la seleziona, un clic fuori chiude senza cambiare.
 * Le voci vengono copiate (fino a 128 righe visibili di 128 byte).
 * @param id Identificatore stabile.
 * @param font Font.
 * @param anchor Angolo di riferimento, come ui_button_labeled().
 * @param margin Distanza dall'angolo.
 * @param scale Dimensione del testo.
 * @param offset_x Spostamento orizzontale.
 * @param offset_y Spostamento verticale.
 * @param width Larghezza.
 * @param options Testi delle voci.
 * @param option_count Numero di voci.
 * @param selected_index Voce selezionata, letta e scritta (limitata all'intervallo valido).
 * @param header_label Se non NULL, testo fisso del pulsante (menu d'azione come "File")
 *        invece della voce corrente.
 * @param style Stile; NULL = tema.
 * @return true solo nel frame in cui la selezione cambia.
 */
bool ui_dropdown(const char *id, Font *font, TextAnchor anchor,
                 float margin, float scale, float offset_x, float offset_y,
                 float width, const char *const *options, int option_count,
                 int *selected_index, const char *header_label,
                 const UIButtonStyle *style);

/**
 * @brief Indica se la lista del dropdown è aperta, per sospendere altre scorciatoie.
 * @param id Id del dropdown.
 * @return true se aperta.
 */
bool ui_dropdown_is_open(const char *id);

/**
 * @brief Apre o chiude da codice una lista già registrata.
 * @param id Id del dropdown.
 * @param open Stato desiderato.
 */
void ui_dropdown_set_open(const char *id, bool open);

/**
 * @brief Disegna le liste dei dropdown aperti, sopra ai controlli normali.
 *
 * Chiamare una sola volta alla fine dell'interfaccia. Con app_run() lo fa
 * GraphicsApp dopo la callback di disegno.
 */
void ui_draw_dropdown_popups(void);

/**
 * @brief Apre una finestra modale centrata, con titolo e pulsante di chiusura.
 *
 * Aprirla chiude i dropdown aperti; la modale blocca l'input dei widget dietro.
 * @code
 * static bool show = false;
 * if (ui_button_labeled("open", "Apri", font, ANCHOR_TOP_LEFT, 0, 14, 20, 20, NULL)) show = true;
 * float cx, cy, cw, ch;
 * if (ui_modal_begin("dialog", "Titolo", font, 500, 300, &show, &cx, &cy, &cw, &ch)) {
 *   // contenuto nell'area cx, cy, cw, ch
 * }
 * ui_modal_end("dialog", show);
 * @endcode
 * @param id Identificatore stabile.
 * @param title Titolo.
 * @param font Font.
 * @param width Larghezza della finestra.
 * @param height Altezza della finestra.
 * @param is_open Stato posseduto dal chiamante: se false non disegna nulla; la X
 *        lo imposta a false.
 * @param out_content_x Riceve il bordo sinistro dell'area del contenuto.
 * @param out_content_y Riceve il bordo superiore dell'area del contenuto.
 * @param out_content_w Riceve la larghezza dell'area del contenuto.
 * @param out_content_h Riceve l'altezza dell'area del contenuto.
 * @return true se la modale è aperta e il contenuto va disegnato.
 * @see @ref confirm_modal.c "Esempio"
 */
bool ui_modal_begin(const char *id, const char *title, Font *font,
                    float width, float height, bool *is_open,
                    float *out_content_x, float *out_content_y,
                    float *out_content_w, float *out_content_h);
/**
 * @brief Chiude l'ambito della modale, dopo i suoi pulsanti d'azione.
 * @param id Lo stesso id di ui_modal_begin().
 * @param is_open Stato aggiornato (false se un'azione l'ha chiusa).
 */
void ui_modal_end(const char *id, bool is_open);
/**
 * @brief Sceglie il widget che riceve il focus quando la modale si chiude.
 *
 * Chiamare dopo ui_modal_begin() e prima della chiusura; il focus non cambia subito.
 * @param modal_id Id della modale aperta.
 * @param widget_id Widget già registrato nell'ambito genitore.
 * @param resume_editing true per riaprire una modifica di testo o numerica;
 *        false per restituire solo il focus di navigazione.
 * @return false se la modale non è aperta o gli id non sono validi.
 */
bool ui_modal_set_return_focus(const char *modal_id,const char *widget_id,bool resume_editing);

/** @} */

#if 1 /* Generic menu API, extracted from the editor guard. */
/** @defgroup ui_menus Menu
 *  @brief Barre dei menu, sottomenu e menu contestuali.
 *
 *  Una sola gerarchia di menu serve barre e menu contestuali: i chiamanti
 *  dichiarano radici e sottomenu durante il disegno normale, e
 *  ui_menu_render_overlay() esegue un solo passaggio di disegno e hit-test in
 *  primo piano. Le voci vengono copiate e conservate fino a reset o
 *  distruzione del contesto; se l'allocazione fallisce il menu interessato si
 *  chiude e la diagnostica segnala @c overflowed.
 *
 *  Un sottomenu è identificato da (popup genitore, voce genitore, id): resta
 *  valido finché viene dichiarato a ogni frame, come nelle barre dei menu, o
 *  finché la gerarchia per cui è stato dichiarato resta aperta, così un menu
 *  contestuale lo dichiara una volta all'apertura. Al massimo 64 sottomenu
 *  vivi; uno in più segnala UI_ERROR_LIMIT.
 *  @{ */

/** @brief Tipo di voce di menu. */
typedef enum {
  UI_MENU_ITEM_ACTION = 0, ///< Voce che esegue un'azione.
  UI_MENU_ITEM_SUBMENU,    ///< Voce che apre un sottomenu.
  UI_MENU_ITEM_SEPARATOR,  ///< Linea di separazione.
} UIMenuItemKind;

/** @brief Voce di menu; le stringhe vengono copiate. */
typedef struct {
  const char *id;         ///< Id restituito quando la voce viene scelta.
  const char *label;      ///< Testo.
  UIMenuItemKind kind;    ///< Tipo.
  const char *submenu_id; ///< Sottomenu aperto (solo UI_MENU_ITEM_SUBMENU).
  const char *shortcut;   ///< Scorciatoia mostrata a destra (solo testo); può essere NULL.
  bool disabled;          ///< Voce non selezionabile.
  bool checked;           ///< Segno di spunta.
} UIMenuItem;

/** @brief Profondità massima dei menu annidati. */
#define UI_MENU_MAX_DEPTH 4

/** @brief Stato dei menu, da ui_menu_get_diagnostics(). Le stringhe sono in prestito. */
typedef struct {
  int active_depth;    ///< Livelli aperti.
  int hovered_depth;   ///< Livello sotto il puntatore, -1 se nessuno.
  int owning_depth;    ///< Livello che possiede l'input.
  bool escape_consumed; ///< Esc consumato dai menu in questo frame.
  bool overflowed;     ///< Un'allocazione è fallita.
  const char *popup_id[UI_MENU_MAX_DEPTH];       ///< Id di ogni livello.
  const char *parent_id[UI_MENU_MAX_DEPTH];      ///< Popup genitore di ogni livello.
  const char *parent_item_id[UI_MENU_MAX_DEPTH]; ///< Voce genitore di ogni livello.
  UIRect anchor[UI_MENU_MAX_DEPTH];              ///< Rettangolo d'ancoraggio di ogni livello.
  UIRect popup[UI_MENU_MAX_DEPTH];               ///< Rettangolo di ogni livello.
  bool opens_left[UI_MENU_MAX_DEPTH];            ///< Il livello si apre verso sinistra.
} UIMenuDiagnostics;

/**
 * @brief Voce di una barra dei menu (per esempio "File"): pulsante che apre un menu.
 * @param id Identificatore stabile del menu radice.
 * @param label Testo del pulsante.
 * @param font Font.
 * @param x Bordo sinistro del pulsante.
 * @param y Bordo superiore del pulsante.
 * @param width Larghezza del menu aperto.
 * @param scale Dimensione del testo.
 * @param items Voci.
 * @param item_count Numero di voci.
 * @param style Stile del pulsante; NULL = tema.
 * @return L'id della voce scelta (in questo menu o nei suoi sottomenu) nel
 *         frame successivo alla scelta, altrimenti NULL.
 */
const char *ui_menu_bar(const char *id, const char *label,
                        Font *font, float x, float y, float width, float scale,
                        const UIMenuItem *items, int item_count,
                        const UIButtonStyle *style);
/**
 * @brief Dichiara il sottomenu aperto da una voce.
 * @param parent_popup_id Id del menu che contiene la voce.
 * @param parent_item_id Id della voce UI_MENU_ITEM_SUBMENU.
 * @param submenu_id Id del sottomenu (lo stesso di UIMenuItem::submenu_id).
 * @param items Voci del sottomenu.
 * @param item_count Numero di voci.
 * @return false con argomenti non validi, limite raggiunto o memoria insufficiente.
 */
bool ui_menu_submit_submenu(const char *parent_popup_id,
                            const char *parent_item_id,
                            const char *submenu_id,
                            const UIMenuItem *items, int item_count);
/**
 * @brief Apre un menu contestuale (per esempio al clic destro).
 * @param id Identificatore stabile del menu.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param width Larghezza.
 * @param items Voci, copiate.
 * @param item_count Numero di voci.
 * @see ui_menu_take_action_id()
 */
void ui_menu_open_context(const char *id, float x, float y, float width,
                          const UIMenuItem *items, int item_count);
/**
 * @brief Ritira la voce scelta in un menu contestuale.
 * @param root_id Id del menu radice.
 * @return L'id della voce scelta, una sola volta; altrimenti NULL.
 */
const char *ui_menu_take_action_id(const char *root_id);
/** @brief Un menu è aperto. @return true se sì. */
bool ui_menu_hierarchy_is_open(void);
/** @brief Chiude tutti i menu aperti. */
void ui_menu_close_hierarchy(void);
/**
 * @brief Disegna i menu aperti e gestisce i loro clic; una volta per frame, dopo il resto dell'interfaccia.
 * @param font Font delle voci.
 */
void ui_menu_render_overlay(Font *font);
/**
 * @brief Legge lo stato dei menu.
 * @param out Riceve la diagnostica.
 * @return false con @p out NULL o senza contesto.
 */
bool ui_menu_get_diagnostics(UIMenuDiagnostics *out);

/** @} */

/**
 * @ingroup ui_layout
 * @brief Intestazione richiudibile in posizione assoluta, senza layout.
 * @param id Identificatore stabile; lo stato è conservato per id.
 * @param label Testo.
 * @param font Font.
 * @param x Bordo sinistro.
 * @param y Bordo superiore.
 * @param width Larghezza.
 * @param scale Dimensione del testo.
 * @return true se la sezione è aperta (stato del frame, prima del clic).
 * @see ui_section_begin() per la versione con layout.
 */
bool ui_collapsible_header(const char *id, const char *label,
                           Font *font, float x, float y, float width,
                           float scale);
/** @ingroup ui_text
 *  @brief Libera le copie usate da annullamento e ripristino dei campi; la chiama app_shutdown(). */
void ui_text_input_reset(void);
#endif

/** @addtogroup ui_buttons
 *  @{ */

/**
 * @brief Pulsante di opzione: uno di un gruppo che condivide @p selected.
 * @param id Identificatore stabile.
 * @param font Font.
 * @param bounds Area, testo compreso.
 * @param label Testo.
 * @param option Valore di questa opzione.
 * @param selected Opzione scelta del gruppo, letta e scritta.
 * @param disabled Opzione non selezionabile.
 * @return true nel frame in cui @p selected cambia.
 */
bool ui_radio_button(const char *id,Font *font,UIRect bounds,const char *label,
                     int option,int *selected,bool disabled);

/** @} */

/** @defgroup ui_feedback Avanzamento e suggerimenti
 *  @brief Barre di avanzamento, tooltip e campi password.
 *  @{ */

/**
 * @brief Barra di avanzamento. Non cattura input.
 * @param font Font dell'etichetta.
 * @param bounds Area.
 * @param fraction Avanzamento, limitato a [0,1].
 * @param indeterminate Animazione continua invece del riempimento.
 * @param phase Fase dell'animazione in secondi, posseduta dal chiamante.
 * @param label Testo; NULL mostra la percentuale (o niente se indeterminata).
 */
void ui_progress_bar(Font *font,UIRect bounds,float fraction,bool indeterminate,
                     float phase,const char *label);
/**
 * @brief Suggerimento mostrato sopra a un widget dopo un'attesa.
 *
 * Chiamare dopo il widget, con il suo id. Un tooltip per frame, disegnato da
 * ui_end_frame() sopra a tutto. Non cattura input.
 * @param target_id Id del widget.
 * @param font Font; deve restare valido fino a ui_end_frame().
 * @param target Area del widget.
 * @param text Testo, copiato fino a 511 byte UTF-8.
 * @param delay Secondi di permanenza del puntatore prima di mostrarlo.
 */
void ui_tooltip(const char *target_id,Font *font,UIRect target,const char *text,float delay);
/**
 * @brief Riga proprietà per una password, con pulsante Mostra/Nascondi.
 *
 * Modifica, annullamento, selezione e incolla funzionano come in
 * ui_text_input(); copia e taglia sono disattivati. Il mascheramento è solo
 * visivo: buffer e cronologia contengono il testo in chiaro.
 * @param layout Layout.
 * @param id Identificatore locale.
 * @param font Font.
 * @param label Etichetta.
 * @param buffer Testo UTF-8 terminato da NUL.
 * @param capacity Capacità in byte, NUL compreso.
 * @param revealed Testo visibile, letto e scritto; inizializzarlo a false.
 * @return true nel frame in cui l'utente conferma con Invio.
 */
bool ui_property_password(UIPropertyLayout *layout,const char *id,Font *font,
                          const char *label,char *buffer,size_t capacity,bool *revealed);

/** @} */
