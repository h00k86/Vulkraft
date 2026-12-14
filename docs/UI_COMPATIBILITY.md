# Compatibilità del framework UI

## Versione e identità del pacchetto

`include/ui/version.h` è l'unica fonte della versione corrente. CMake,
strumenti Python e archivio sorgente leggono le tre componenti decimali.
`UI_VERSION_STRING` identifica gli header usati nella compilazione;
`ui_version_string()` identifica il core effettivamente collegato, anche senza
un contesto. Il puntatore restituito ha durata statica e non va liberato.
`UIFramework_VERSION` espone la versione nei consumatori CMake.

La versione è accompagnata dal manifest e dall'hash dell'archivio: un vecchio
snapshot di sviluppo con lo stesso numero non sostituisce il pacchetto di
riferimento. Conservare il checksum insieme all'SDK usato dall'applicazione.

## API pubbliche e implementazione privata

Il contratto pubblico comprende gli header UI installati (`ui.h`, `version.h`,
`error.h`, `renderer.h`, `draw_list.h`, `file_picker.h`), il backend opzionale
`backends/ui_sdl2.h` e i tipi di supporto inclusi da questi header. I target
esportati sono `UIFramework::core`, `UIFramework::picker` e `UIFramework::sdl2`.
Il picker e SDL richiedono il relativo componente, anche quando un header è
disponibile nell'installazione. Proprietà e durata delle risorse sono descritte
in [UI_API.md](UI_API.md) e negli header delle rispettive API.

I file in `src/`, i nomi `*_internal.h`, layout fisico dei contesti, capacità
interne delle cache e strumenti di benchmark non costituiscono API pubbliche.
Non includere header privati o collegare direttamente funzioni interne.
L'host APP/GLFW/Vulkan del checkout non è parte del pacchetto UI standalone.

## Regole per le versioni 0.x

- Una patch incrementa PATCH per correzioni compatibili con le chiamate
  pubbliche documentate. Non cambia firme, proprietà delle risorse o significato
  degli esiti; la correzione di un comportamento errato viene descritta nel changelog.
- Un'aggiunta pubblica o una modifica incompatibile incrementa MINOR e azzera
  PATCH. Per una modifica incompatibile il changelog indica come migrare.
- I dettagli privati possono cambiare; non sono garantiti sizeof del contesto,
  indirizzi di memoria tra reset o prestazioni identiche tra versioni.
- Ricompilare applicazione e librerie statiche dopo ogni aggiornamento. Non è
  garantita la compatibilità ABI tra versioni, nemmeno per una patch. Usare
  header e librerie dello stesso pacchetto; l'uguaglianza della stringa versione
  non sostituisce il controllo del manifest per vecchi snapshot di sviluppo.

CMake conserva `ExactVersion`: le richieste con un numero diverso non vengono
considerate automaticamente compatibili. Aggiornare esplicitamente la versione
richiesta dal progetto consumatore dopo aver letto il changelog.

## Garanzie operative e limiti

Le API UI con stato richiedono contesto corrente, thread principale e assenza
di rientranza dalle callback. Non viene aggiunta sicurezza per l'uso concorrente.
La ricompilazione non rimuove questi vincoli né quelli di durata di font,
texture, backend e liste differite.

Le verifiche disponibili coprono Linux/X11 sul sistema di sviluppo, renderer
simulati, SDL2 e l'host Vulkan del checkout. Non certificano Windows, macOS,
Wayland, altre GPU, shaping/grafemi/IME, accessibilità o LeakSanitizer.
Il riepilogo di una versione distingue verifiche automatiche correnti,
evidenze native precedenti e aspetti non verificati.

## Migrazione a 0.2.0

Le etichette dei widget restano nella forma fornita dall'applicazione;
`ui_set_sentence_case(true)` abilita esplicitamente una normalizzazione ASCII
per le etichette tutte maiuscole nel contesto corrente. La preferenza è isolata
per contesto e il reset la disattiva. Non modifica i buffer di testo dell'utente.

Esc chiude la modale attiva anche con un editor focalizzato. Gli overlay
menu/dropdown aperti mantengono precedenza e consumano una singola pressione.
La responsabilità di annullare i dati del dialogo resta dell'applicazione.

Autofocus e ripristino del focus non implicano input da tastiera; l'anello
segue il metodo di input attivo. Dettagli in
[UI_INTEGRATION_BEHAVIOR.md](UI_INTEGRATION_BEHAVIOR.md). Ricompilare consumatori
e librerie con la stessa versione; i package CMake richiedono la versione esatta.

## Migrazione a 0.3.0

L'API opzionale `ui_set_sentence_case_exceptions(words, count)` preserva parole
ASCII esatte con sentence case attivo. Nessun elenco è installato per default;
le chiamate precedenti mantengono il loro comportamento. L'host possiede array
e stringhe fino a sostituzione/reset/distruzione del contesto. Il contratto e
l'esempio sono in [UI_INTEGRATION_BEHAVIOR.md](UI_INTEGRATION_BEHAVIOR.md).

## Migrazione a 0.4.0

`ui_property_color` conserva firma e comportamento. Per un segnale di inizio
del trascinamento RGB e/o canali interi a riposo usare `ui_property_color_ex`
con `UIColorPickerOptions`; dettagli in [UI_API.md](UI_API.md).
Gli ID dei controlli figli restano privati: l'undo non deve consultarli.
I tab accorciano automaticamente le etichette: eliminare le abbreviazioni
manuali dell'host quando non servono ad altri scopi.

## Migrazione a 0.5.0

Aggiunte pubbliche: `ui_text_input_ex`, `ui_icon_button`, `ui_list`, `ui_tree`,
`ui_property_color_rgba`, `ui_color_to_hsv` e `ui_color_from_hsv`.
Le firme delle funzioni precedenti non cambiano. `UIColor` rimane RGB;
`UIColorRGBA` è un tipo separato. Inizializzare a zero `UIColorPickerOptions`
o usare inizializzatori designati: il nuovo membro `mode` a zero mantiene RGB.
Header e librerie vanno ricompilati insieme. Dettagli d'uso e limiti SDR,
selezione singola e cache HSV sono in [UI_API.md](UI_API.md).

## Migrazione a 0.6.0

`UICollectionResult` aggiunge `clicked_index` e `accessory_index`, entrambi -1
quando non attivati. Ricompilare libreria e host: la struttura di ritorno cambia.
`ui_tree` mantiene firma e semantica; per i bottoni di riga usare `ui_tree_ex`,
`UITreeOptions` e `UITreeAccessory`. I nodi esistenti non cambiano struttura.
Le icone dei gizmo sono aggiunte dopo `UI_ICON_TEXTURE`, il cui valore rimane
invariato. `UI_ICON_COUNT` è una sentinella e non un'icona disegnabile.
Con integer_channels l'alfa a riposo diventa compatta, senza arrotondare il valore.

## Migrazione a 0.7.0

Aggiunta compatibile alle chiamate esistenti: `ui_text_editor`, opzioni e risultato.
`UI_OPERATION_TEXT_EDITOR` è aggiunto in coda all'enum degli errori. Ricompilare
core e consumatori; aggiungere `src/ui/ui_text_editor.c` agli import con liste di
sorgenti esplicite. Il nuovo editor condivide cache/focus dei campi testo; le
scorciatoie dei campi monoriga non cambiano. Dentro il solo editor multilinea Tab
inserisce un tab e Shift+Tab cambia widget. Vedere [UI_TEXT_EDITOR.md](UI_TEXT_EDITOR.md).

## Migrazione a 0.11.0

Aggiunte pubbliche: `ui_drag_float`, `ui_property_drag_float`,
`UIDragFloatOptions` e `UIDragResult`, con `UI_OPERATION_DRAG_FLOAT` in coda
all'enum degli errori. Nessuna firma esistente cambia e nessun file sorgente
nuovo; lo stato interno degli slider cambia dimensione: ricompilare core e
consumatori. Contratto in [UI_API.md](UI_API.md#valore-trascinabile), guida in
[UI_DRAG_FLOAT.md](UI_DRAG_FLOAT.md).

Gli header pubblici hanno ora commenti Doxygen (`make docs`). Il codice non
cambia: alcuni campi prima dichiarati insieme (`int a, b;`) sono su righe
separate, con stessi tipi, ordine e layout in memoria. Nessuna modifica per i
consumatori oltre alla ricompilazione.

## Migrazione a 0.10.0

Aggiunte pubbliche: `ui_table` e i tipi `UITableColumn`, `UITableSort`,
`UITableCellFn`, `UITableResult`, `UITableAlign`, con `UI_OPERATION_TABLE` in
coda all'enum degli errori. Nessuna firma esistente cambia. Ricompilare core e
consumatori; chi importa i sorgenti con una lista esplicita aggiunge
`src/ui/ui_table.c`. Contratto in [UI_API.md](UI_API.md#tabella).

Picker: `UIFilePickerRequest.favorites_key` deve essere un nome di file
semplice (1..31 caratteri `[A-Za-z0-9._-]`, senza `.` iniziale); altrimenti
`ui_file_picker_open` rifiuta la richiesta come un filtro non valido. Le chiavi
con separatori non salvavano comunque nulla: sostituirle con un nome semplice.
Una conferma che non può restituire un percorso lascia il picker aperto con
un messaggio, invece di non fare nulla.

## Migrazione a 0.9.0

Tutte le voci aggiungono valori in coda a `UIErrorOperation` e cambiano lo
stato interno: ricompilare core, picker e consumatori. Nessuna firma cambia.
I sottomenu inviati con `ui_menu_submit_submenu` restano validi finché l'host
li ripete a ogni frame o finché la loro gerarchia è aperta; a menu chiusi quelli
non ripetuti vengono ritirati (dettagli nel changelog).

### Aree di scorrimento

`UI_OPERATION_SCROLL` è aggiunto in coda all'enum degli errori e lo stato
interno delle aree cambia dimensione: ricompilare core e consumatori. Nessuna
firma cambia. Un'area la cui posizione era stata riciclata riparte da offset 0
(prima, oltre la 32ª area distinta, non scorreva affatto). Gli host che
generavano id per aggirare il limite possono tornare a id semantici.

### Intestazioni comprimibili

`UI_OPERATION_COLLAPSIBLE_HEADER` è aggiunto in coda all'enum degli errori, dopo
`UI_OPERATION_SCROLL`, e lo stato interno dei pannelli cambia dimensione:
ricompilare core e consumatori. Nessuna firma cambia. Un'intestazione il cui
stato era stato riciclato torna espansa, che è il suo stato predefinito (prima,
oltre la 64ª intestazione distinta, non si comprimeva affatto).

### Modali

`UI_OPERATION_MODAL` è aggiunto in coda all'enum degli errori, dopo
`UI_OPERATION_COLLAPSIBLE_HEADER`, e lo stato interno delle modali cambia
dimensione: ricompilare core e consumatori. Nessuna firma cambia. Prima, dalla
17ª modale distinta di una sessione in poi, il dialogo veniva disegnato senza
possedere l'input: i widget dietro restavano cliccabili e la tastiera non
entrava nel dialogo. `UIInputDiagnostics.active_modal_id` indica ora la modale
aperta per ultima, non quella registrata per ultima.

### Limiti di slider, campi numerici e sezioni

`UI_OPERATION_SLIDER`, `UI_OPERATION_FLOAT_FIELD` e `UI_OPERATION_SECTION`
sono aggiunti in coda all'enum degli errori, dopo `UI_OPERATION_MODAL`:
ricompilare core e consumatori. Nessuna firma cambia. Il comportamento oltre il
limite è lo stesso di prima; cambia solo che ora l'host lo vede in
`ui_context_error`.

## Migrazione a 0.8.0

`UIFilePickerRequest` aggiunge campi in coda: lista di suffissi, estensione
predefinita e target di ritorno. Le richieste azzerate o con inizializzatori
preesistenti mantengono il filtro singolo. Ricompilare core, modulo picker e host.
Le nuove liste hanno semantica SAVE esplicita, descritta in
[UI_PICKER_FOCUS.md](UI_PICKER_FOCUS.md); il filtro è sensibile alle maiuscole.
Il ritorno dalle modali riprende l'editing attivo prima della loro apertura;
le applicazioni che vogliono solo focus di navigazione possono chiamare
`ui_modal_set_return_focus(modale, widget, false)` durante il dialogo.
