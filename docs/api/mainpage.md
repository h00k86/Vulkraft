# GraphicsApp e UIFramework {#mainpage}

Reference dell'API pubblica, generata dai commenti degli header con
`make docs`. Le guide di approfondimento sono in `docs/` (per esempio
`docs/UI_API.md`, `docs/UI_DRAG_FLOAT.md`, `docs/UI_FILE_PICKER.md`).

## Da dove iniziare

- **Un'applicazione con finestra:** [GraphicsApp](@ref app), poi
  l'esempio hello_box.c.
- **Solo la UI, con un proprio motore grafico:** UIRenderer in ui/renderer.h,
  UIFrameInput in ui/ui.h e l'esempio standalone_box.c.
- **Un widget specifico:** l'elenco degli argomenti nel menu a sinistra.

Ogni widget si chiama una volta per frame, dentro la callback di disegno.
I valori (testo, numeri, selezioni) restano dell'applicazione e vengono
modificati in place; la UI conserva solo lo stato di interazione, legato
all'`id` del widget. Un pulsante restituisce `true` nel frame del clic:

```c
if (ui_button_labeled("save", "Salva", font, ANCHOR_TOP_LEFT, 0, 16, 20, 20, NULL))
  save_document();
```

## Argomenti

| Argomento | Contenuto |
|---|---|
| @ref app | Ciclo di vita: app_init(), app_run(), app_shutdown() |
| @ref app_draw | Testo, rettangoli, linee e immagini |
| @ref ui_context | Contesto UI, backend, clipboard, errori |
| @ref ui_frame | Frame, input e puntatore |
| @ref ui_theme | Tema e colori |
| @ref ui_layout | Layout, pannelli, sezioni, scorrimento, divisori, clip |
| @ref ui_buttons | Pulsanti, caselle, interruttori, radio, icone |
| @ref ui_values | Slider, campi numerici, valori trascinabili |
| @ref ui_properties | Righe di un pannello proprietà |
| @ref ui_text | Campi di testo ed editor multilinea |
| @ref ui_collections | Liste, alberi, tabelle, schede |
| @ref ui_overlays | Dropdown e modali |
| @ref ui_menus | Barre dei menu e menu contestuali |
| @ref ui_feedback | Avanzamento, tooltip, password |
| @ref ui_notifications | Notifiche temporanee |
| @ref ui_ids | Id composti |
| @ref ui_capture | Cattura dell'input |
| @ref ui_file_picker | Selettore di file |
| @ref ui_draw_list | Registrazione dei comandi di disegno |

## Esempi {#ui_examples}

Programmi completi in `examples/basic/`, compilati da `make examples` in
`build/example-<nome>.out`:

| Esempio | Cosa mostra |
|---|---|
| hello_box.c | Inizializzazione, finestra, un box con testo e pulsante |
| button_counter.c | Pulsanti, stato dell'applicazione, ancoraggi, stili |
| property_panel.c | Pannello di proprietà: testo, casella, valore trascinabile, slider, intero, menu, colore |
| layout_scroll.c | Righe, sezioni richiudibili, area scorrevole |
| confirm_modal.c | Modale di conferma, anche alla chiusura della finestra |
| standalone_box.c | Solo la UI, con un backend proprio e input scritto a mano |

@example hello_box.c
Inizializza GraphicsApp, apre una finestra e disegna un box con un pulsante.

@example button_counter.c
Pulsanti che modificano lo stato dell'applicazione; ancoraggi e stili.

@example property_panel.c
Pannello di proprietà con i controlli più comuni, compreso ui_drag_float().

@example layout_scroll.c
Layout a righe, sezioni richiudibili e area scorrevole.

@example confirm_modal.c
Modale di conferma, usata anche da close_requested alla chiusura della finestra.

@example standalone_box.c
La UI senza GraphicsApp: un UIRenderer che stampa i comandi e input da UIFrameInput.
