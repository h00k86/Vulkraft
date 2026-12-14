# Changelog UI Framework

## UIFramework 0.11.0 / GraphicsApp 0.13.0

Aggiunte pubbliche: `ui_drag_float`, `ui_property_drag_float`,
`UIDragFloatOptions`, `UIDragResult` e `UI_OPERATION_DRAG_FLOAT` in coda a
`UIErrorOperation`. Nessun sorgente nuovo nel core; lo stato interno degli
slider cambia dimensione: ricompilare core, picker e consumatori con gli header
dello stesso snapshot. Migrazione in
[UI_COMPATIBILITY.md](docs/UI_COMPATIBILITY.md#migrazione-a-0110).

- Reference HTML dell'API in stile Javadoc: `make docs` (Doxygen) genera
  `build/docs/html/index.html` dai commenti degli header pubblici di UI e
  GraphicsApp, raggruppati per argomento, in italiano. Ogni funzione, tipo e
  campo pubblico è documentato; `make docs` fallisce su qualsiasi avviso e la
  validazione lo esegue quando Doxygen è installato. Le dichiarazioni non
  cambiano: alcuni campi dichiarati insieme (`int a, b;`) sono ora su righe
  separate, con identico layout in memoria.
- Esempi piccoli e completi in `examples/basic/`, ognuno con la propria `main`
  (`make examples`): finestra con un box, pulsanti, pannello di proprietà,
  layout e scorrimento, modale di conferma, UI senza GraphicsApp. L'ultimo
  viene eseguito da `make test`; tutti vengono compilati dalla validazione.
- Corretto il commento di `ui_checkbox`: `scale` è la dimensione del testo in
  pixel, non un fattore (con 1 la casella risulta quasi invisibile).
- Nuovo controllo `ui_drag_float` e riga `ui_property_drag_float`: si trascina
  in orizzontale per cambiare il valore (soglia 3 px, senza deriva, limitato a
  min/max), un clic o Invio aprono la modifica testuale, Sinistra/Destra fanno
  un passo con Shift/Ctrl per passi fini o ampi. `drag_started`/`drag_ended`
  delimitano un gesto per l'annullamento. Esempio "Esposizione" nella scena di
  riferimento. Aggiunge `UI_OPERATION_DRAG_FLOAT` in coda all'enum degli
  errori: ricompilare core e consumatori.
- Se l'host cambia `speed` a metà trascinamento (Shift/Ctrl per passi fini o
  rapidi) il valore prosegue da quello corrente invece di saltare; con il tema
  `paper_panels` il campo usa il pannello di carta come `ui_float_field`.
- Nuova guida [docs/UI_DRAG_FLOAT.md](docs/UI_DRAG_FLOAT.md) con esempi
  (riga proprietà, annullamento per gesto, Shift/Ctrl, vettore XYZ, interi,
  unità). Gli esempi vengono estratti dal markdown, compilati ed eseguiti da
  `make test` (`tools/extract_doc_examples.py`, `tests/ui_drag_float_doc_test.c`).

## UIFramework 0.10.0 / GraphicsApp 0.12.0

Aggiunta pubblica: `ui_table` e `UI_OPERATION_TABLE` in coda a
`UIErrorOperation`. Ricompilare core, picker e consumatori con gli header dello
stesso snapshot; chi importa i sorgenti con una lista esplicita aggiunge
`src/ui/ui_table.c`. Migrazione in
[UI_COMPATIBILITY.md](docs/UI_COMPATIBILITY.md#migrazione-a-0100).

- Nuovo widget `ui_table`: colonne con intestazione, ordinamento richiesto al
  clic (l'host ordina i dati), larghezze ridimensionabili dal bordo con minimo,
  allineamento a destra, selezione singola con mouse e tastiera, scroll
  verticale. Le celle sono chieste all'host solo per le righe visibili, fino a
  1.000.000 di righe. Esempio nel tab "Tabella" della scena di riferimento.
  Aggiunge `UI_OPERATION_TABLE` in coda all'enum degli errori e il sorgente
  `src/ui/ui_table.c`: ricompilare core e consumatori e aggiungerlo agli import
  con liste di sorgenti esplicite.
- Picker: se la conferma non può restituire un percorso (file evidenziato
  rimosso nel frattempo, o buffer di uscita troppo corto) il picker resta
  aperto e mostra il motivo ("File non trovato" o "Percorso troppo lungo").
  Prima non diceva nulla e lasciava aperto lo scope della propria modale fino
  a fine frame: i widget dell'host disegnati dopo il picker in quel frame non
  erano bloccati. Vale anche per "Sovrascrivi".
- Picker: `favorites_key` deve essere un nome di file semplice (1..31 caratteri
  `[A-Za-z0-9._-]`, senza `.` iniziale); altrimenti la richiesta è rifiutata
  come un filtro non valido. Prima una chiave con `/` disattivava in silenzio
  il salvataggio di preferiti e recenti.

## UIFramework 0.9.0 / GraphicsApp 0.11.0

Aggiunte pubbliche: nuovi valori in coda a `UIErrorOperation`. Ricompilare
core, picker e consumatori con gli header dello stesso snapshot; migrazione in
[UI_COMPATIBILITY.md](docs/UI_COMPATIBILITY.md#migrazione-a-090).

- I sottomenu inviati con `ui_menu_submit_submenu` sono dichiarazioni: restano
  validi finché l'host li ripete a ogni frame o finché la gerarchia per cui
  sono stati inviati è aperta; a menu chiusi quelli non ripetuti nell'ultimo
  frame vengono ritirati a inizio frame e la loro memoria è riusata. Prima la
  tabella non si svuotava mai: un host i cui identificatori cambiavano col
  contesto la riempiva e i sottomenu nuovi non si aprivano più.
- Sottomenu vivi contemporaneamente: da 16 a 64.
- Lo stato delle aree di scorrimento è una cache limitata (32 aree), non più un
  elenco che cresce per tutta la sessione. Prima, dalla 33ª area distinta in
  poi, ogni nuovo id restava senza stato e in silenzio: l'area non scorreva
  più. Ora si ricicla l'area vista meno di recente, mai una già usata nel frame
  corrente né una in trascinamento; l'area riciclata riparte da offset 0. Più
  di 32 aree nello stesso frame segnalano `UI_ERROR_LIMIT` con il nuovo
  `UI_OPERATION_SCROLL`, in coda all'enum: ricompilare core e consumatori.
  Vedere [UI_SCOPE_CLIPS.md](docs/UI_SCOPE_CLIPS.md#capacità-delle-aree-di-scorrimento).
- Lo stato delle intestazioni comprimibili (`ui_collapsible_header`) è una
  cache limitata (64 intestazioni), con la stessa regola delle aree di
  scorrimento. Prima, dalla 65ª intestazione distinta di una sessione in poi,
  il clic non la comprimeva più (con un solo errore nel log). Ora si ricicla
  l'intestazione vista meno di recente, mai una già mostrata nel frame
  corrente; quella riciclata torna espansa. Più di 64 intestazioni nello
  stesso frame segnalano `UI_ERROR_LIMIT` con il nuovo
  `UI_OPERATION_COLLAPSIBLE_HEADER`, in coda all'enum: ricompilare core e
  consumatori.
- Lo stato delle modali è una cache limitata (16 modali), con la stessa regola.
  Prima, dalla 17ª modale distinta di una sessione in poi, il dialogo non
  aveva stato: era disegnato ma non possedeva l'input, quindi i widget dietro
  restavano cliccabili. Ora si ricicla la modale chiusa vista meno di recente,
  mai una aperta, una già vista nel frame corrente o una a cui la navigazione
  deve ancora restituire il focus. Più di 16 modali aperte insieme segnalano
  `UI_ERROR_LIMIT` con il nuovo `UI_OPERATION_MODAL`, in coda all'enum:
  ricompilare core e consumatori. `active_modal_id` nella diagnostica
  dell'input indica la modale aperta per ultima.
- Slider, campi numerici e sezioni oltre la capacità nello stesso frame (64,
  96 e 64) segnalano `UI_ERROR_LIMIT` con i nuovi `UI_OPERATION_SLIDER`,
  `UI_OPERATION_FLOAT_FIELD` e `UI_OPERATION_SECTION`, come gli altri widget
  con stato. Prima slider e sezioni scrivevano solo nel log e i campi numerici
  non segnalavano nulla, mentre lo slider o il campo in più non veniva
  disegnato. Nuovi valori in coda all'enum: ricompilare core e consumatori.

## UIFramework 0.8.0 / GraphicsApp 0.10.0

- Il file picker accetta fino a 16 estensioni copiate dalla richiesta. Il filtro
  singolo resta disponibile. Il salvataggio con lista conserva i suffissi ammessi
  e aggiunge solo l'estensione predefinita esplicitamente indicata; suffissi
  estranei e filtri malformati sono rifiutati.
- Le modali sospendono e riprendono l'editing attivo, conservando cursore,
  selezione, storia, baseline Esc dei campi monoriga e bozze numeriche.
- `ui_modal_set_return_focus` permette all'host di scegliere un widget del padre;
  il picker espone `return_focus`/`resume_editing` anche per apertura da menu.
- Rilascio esplicito cattura e perdita focus finestra cancellano la ripresa;
  gli eventi della chiusura non vengono inoltrati al widget ripristinato.
- Ricompilare core, picker e consumatori con gli header dello stesso snapshot.


## UIFramework 0.7.0 / GraphicsApp 0.9.0

- Aggiunto `ui_text_editor`: buffer UTF-8 multilinea dell'host, editing LF/tab,
  clipboard con normalizzazione CRLF/CR, undo/redo condiviso, selezione con
  mouse/tastiera, scorrimento verticale/orizzontale e scrollbar, numeri di riga.
- Aggiunti modalità sola lettura, richiesta Ctrl+S, posizione cursore e comandi
  dell'host per raggiungere/evidenziare una riga. Esc lascia il testo intatto.
- Dentro il nuovo editor Tab inserisce un tab; Shift+Tab cambia focus. Il
  comportamento dei campi monoriga resta invariato. Ricompilare core e host.
- Limite esplicito del buffer: 32768 byte incluso NUL. Nessun filesystem,
  compilatore, evidenziazione sintattica o runtime di scripting nel componente.


## 0.6.0 — eventi e accessori delle righe

- `UICollectionResult.clicked_index` segnala anche clic su righe già selezionate,
  distinguendoli da selezione, espansione e attivazione da tastiera.
- `ui_tree_ex` aggiunge accessori di riga con icona, testo facoltativo, tooltip,
  selected/disabled e navigazione Tab. `accessory_index` segnala l'azione
  senza cambiare selezione, espansione o attivazione del nodo.
- Icone geometriche `UI_ICON_MOVE`, `UI_ICON_ROTATE`, `UI_ICON_SCALE`;
  l'icona texture conserva il suo valore e supporta gli asset dell'host.
- Alfa compatta con integer_channels: `1`, `0.6`, mantenendo precisione e frazioni.
- Demo aggiornata con azioni occhio/lucchetto; test per mouse, tastiera,
  clic ripetuti, annullamento del click e spazio riservato ai bottoni.
- GraphicsApp 0.8.0 richiede UIFramework 0.6.0. Ricompilare l'host per la nuova
  dimensione di UICollectionResult; le chiamate esistenti restano valide.

## 0.5.0 — campi, icone, liste e colore RGBA/HSV

- `ui_text_input_ex` con segnaposto disegnato separatamente dal buffer e dalla
  cronologia; le chiamate precedenti e i campi password restano compatibili.
- `ui_icon_button` con icone geometriche integrate o texture dell'host, testo
  facoltativo, stati selected/disabled e interazione standard mouse/tastiera.
- `ui_list` e `ui_tree` con dati/espansione dell'host, selezione singola,
  scorrimento e navigazione; risultati distinti per selezione, espansione,
  attivazione. Disegno limitato alle righe visibili.
- `UIColorRGBA`, conversioni HSV e modalità HSV nelle opzioni del picker:
  riquadro SV, tonalità, H/S/V e alfa indipendente con anteprima a scacchiera.
  `UIColor` e il picker RGB precedente mantengono la loro API. HDR separato.
- Memoria HSV per contesto/ID con cache riutilizzabile; diagnostica
  `UI_OPERATION_COLOR_PICKER` su esaurimento. Nessuna dipendenza dal backend.
- Demo condivisa, test di interazione e confronto pixel SDL immediato/differito.
- GraphicsApp 0.7.0 richiede UIFramework 0.5.0. Ricompilare host e librerie:
  `UIColorPickerOptions` ha un nuovo membro `mode` (zero-inizializzare).

## 0.4.0 — integrazione colore e tab

- Nuova `ui_property_color_ex`: opzioni facoltative e segnale pubblico
  `out_drag_started`, senza dipendere dagli ID dei controlli RGB interni.
  La funzione precedente resta disponibile con il comportamento preesistente.
- `UIColorPickerOptions.integer_channels` arrotonda soltanto il testo dei canali
  a riposo; editing preciso e colore originale non vengono modificati dal disegno.
- Tab con etichette accorciate mediante `...`, misurate dal renderer e ritagliate
  sul bordo del tab, senza spezzare UTF-8 o cambiare selezione/etichette host.
- Esempio Opzioni aggiornato e regressioni su gesti, tastiera, precisione del
  colore, campi attivi, tab stretti e testo Unicode/lungo.
- GraphicsApp 0.6.0 richiede UIFramework 0.4.0; ricompilazione necessaria.

## 0.3.1 — rilascio della tastiera e numeri compatti

- Il focus lasciato da un clic non cattura la tastiera; Tab e la navigazione
  esplicita continuano a farlo. Testo/numeri in editing e overlay catturano
  sempre, indipendentemente da come sono stati attivati.
- Invio/Esc terminano l'editing e rilasciano la cattura conservando la posizione
  per Tab. Una scorciatoia successiva non riapre il campo. Click, Tab, focus
  programmato e Invio consentono di riprendere l'editing.
- Numeri float compatti con precisione sufficiente a ricostruire lo stesso
  valore, senza modificare il modello. Testo numerico ritagliato al campo;
  durante l'editing resta visibile la parte finale. Ammessi esponenti e `+`
  nell'editing float, con la stessa validazione alla conferma.
- GraphicsApp 0.5.1 richiede UIFramework 0.3.1; ricompilare host e librerie.

## 0.3.0 — sigle nelle etichette

- Nuova `ui_set_sentence_case_exceptions`: elenco facoltativo per contesto di
  parole ASCII da conservare con sentence case attivo, senza vocabolario
  incorporato o allocazioni; array e stringhe sono presi in prestito.
- Confronto esatto per parola, sensibile alle maiuscole, anche in presenza
  di punteggiatura; reset e sostituzione eliminano la configurazione precedente.
- Test su testo disegnato, parole composte, confini UTF-8, troncamento,
  input non valido e isolamento dei contesti.
- GraphicsApp 0.5.0 richiede UIFramework 0.3.0; ricompilazione necessaria.

## 0.2.0 — comportamento di integrazione UI

- Etichette conservate come fornite; nuova opzione per contesto
  `ui_set_sentence_case`, disattivata per default.
- Esc chiude direttamente la modale attiva anche con un editor focalizzato;
  popup e menu conservano la priorità e consumano l'evento.
- Anello di focus solo per navigazione da tastiera: autofocus, ripristino
  e sostituzione di controlli non promuovono il mouse a tastiera.
- Prove permanenti per input misto, ripristino focus, annullamento modale,
  etichette effettivamente disegnate e isolamento/reset dei contesti.
- GraphicsApp 0.4.0 richiede UIFramework 0.2.0; ricompilazione necessaria.

## 0.1.0 — versione di riferimento, 4 novembre 2026

Prima base documentata del pacchetto UI standalone. Le copie di sviluppo che
riportavano già 0.1.0 non identificano necessariamente gli stessi sorgenti:
per questa versione fanno fede manifest e SHA-256 del pacchetto consegnato.

- Core C11 indipendente da GLFW/SDL/Vulkan, contesto opaco, input esplicito,
  renderer a callback e draw list differita.
- Widget di base, layout/proprietà, tab/splitter, menu gerarchici, dialoghi,
  color picker, editing per scalari Unicode UTF-8, clipboard dell'host e undo/redo.
- Picker filesystem e backend SDL2 opzionali, selezionabili tramite componenti
  CMake; esempio editor con salvataggio atomico e rilevamento dei conflitti.
- Riserve dinamiche riutilizzabili per testi differiti, owner degli eventi,
  opzioni dropdown e voci menu; diagnostica tipizzata nei punti documentati.
- Test di guasto e sessioni prolungate sul core e sull'editor reale.
- Versione centralizzata in `include/ui/version.h`, macro `UI_VERSION_*` e
  funzione `ui_version_string()` per interrogare il core collegato.
- Archivio sorgente normalizzato, manifest SHA-256, checksum dell'archivio e
  riepilogo delle verifiche associato all'esatto archivio controllato.

Compatibilità, limiti e aggiornamenti: `UI_COMPATIBILITY.md`.
Riproduzione del pacchetto: `UI_RELEASE.md`. Nel repository i due documenti
sono in `docs/`; nell’installazione sono accanto a questo changelog.
