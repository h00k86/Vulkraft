# Valore trascinabile (`ui_drag_float`)

Un campo numerico che si cambia trascinando in orizzontale, come nei pannelli
proprietà degli editor 3D. È pensato per valori continui da regolare a occhio
(esposizione, rugosità, velocità, angoli), dove uno slider occuperebbe troppo
spazio e un campo di testo richiederebbe di digitare ogni tentativo. Resta
possibile scrivere il valore esatto: un clic apre la modifica testuale.

Aggiunto dopo UIFramework 0.10.0, non ancora in una versione rilasciata (vedi
[compatibilità](UI_COMPATIBILITY.md)).
Il contratto breve è nella [panoramica delle API](UI_API.md#valore-trascinabile);
questa pagina lo descrive per intero, con esempi.

## API

<!-- esempio: non compilato -->
```c
typedef struct {
  float speed;      /* valore per pixel; 0: (max-min)/400, al massimo 1 */
  int decimals;     /* testo a riposo: 0..9, oppure -1 per la forma esatta più breve */
  float text_scale; /* 0: 14 */
} UIDragFloatOptions;

typedef struct { bool changed, drag_started, drag_ended, editing; } UIDragResult;

UIDragResult ui_drag_float(const char *id, Font *font, UIRect bounds, float *value,
                           float min, float max, const UIDragFloatOptions *options);

UIDragResult ui_property_drag_float(UIPropertyLayout *layout, const char *id,
                                   Font *font, const char *label, float *value,
                                   float min, float max,
                                   const UIDragFloatOptions *options);
```

| Parametro | Significato |
|---|---|
| `id` | Identificatore stabile del widget. `ui_property_drag_float` lo passa a `ui_scoped_id`, `ui_drag_float` lo usa così com'è. |
| `font` | Font del testo; obbligatorio. |
| `bounds` | Area del campo in pixel virtuali; larghezza e altezza devono essere positive. |
| `value` | Valore del modello, letto e scritto nello stesso frame. Deve essere finito. |
| `min`, `max` | Limiti inclusi, finiti, con `min <= max`. Valgono per trascinamento, frecce e testo. |
| `options` | Può essere `NULL`: velocità automatica, forma esatta, testo 14. |

`options` con tutti i campi a zero significa velocità automatica e **zero
decimali**: per la forma esatta impostare `.decimals = -1`. Con
`ui_property_drag_float`, `text_scale = 0` segue la scala del layout
(`14 * layout->scale`).

### Risultato

| Campo | Vero nel frame in cui… |
|---|---|
| `changed` | `*value` è cambiato (trascinamento, frecce o conferma del testo). |
| `drag_started` | il puntatore supera la soglia di 3 px: inizia un gesto. Il valore non è ancora cambiato. |
| `drag_ended` | il pulsante viene rilasciato dopo un gesto iniziato. |
| `editing` | la modifica testuale è aperta (anche nel frame in cui si apre). |

Ogni `drag_started` è seguito da un solo `drag_ended`. Un clic senza movimento
non produce né l'uno né l'altro: apre la modifica testuale.

## Comportamento

### Mouse

- **Passaggio sopra il campo:** lo sfondo si schiarisce e ai lati compaiono due
  frecce, che indicano che il campo si trascina.
- **Pressione e trascinamento:** sotto i 3 px non succede nulla, perché potrebbe
  ancora essere un clic. Oltre la soglia il gesto parte dalla posizione corrente,
  quindi il valore non salta di 3 px. Durante il gesto il bordo prende il colore
  d'accento.
- **Calcolo senza deriva:** il valore è `valore alla pressione + spostamento ×
  speed`, non una somma di piccoli incrementi. Tornando con il mouse al punto di
  partenza si ritrova il valore esatto.
- **Fuori dal campo:** il gesto continua anche quando il puntatore esce dal
  campo o dalla finestra, e il valore resta tra `min` e `max`.
- **Clic senza movimento:** al rilascio si apre la modifica testuale.

### Tastiera

| Tasto | Senza modifica aperta | Con modifica aperta |
|---|---|---|
| Tab / Shift+Tab | porta il focus sul campo senza aprire la modifica | sposta il focus e chiude la modifica senza confermare |
| Sinistra / Destra | cambia di `speed × 10` | — |
| Shift + Sinistra/Destra | passo × 0,1 | — |
| Ctrl + Sinistra/Destra | passo × 10 | — |
| Invio | apre la modifica con il valore attuale | conferma e limita a `[min, max]` |
| un carattere | apre la modifica e **sostituisce** il valore | inserisce cifre, segno, punto ed esponente; ignora il resto |
| Esc | — | ripristina il valore di prima della modifica |
| Ctrl+A | — | svuota il testo |
| Backspace | — | cancella l'ultimo carattere |

Testo non valido (per esempio `1.2.3`) colora il campo d'errore, mostra un
avviso e lascia la modifica aperta. Un clic fuori dal campo chiude la modifica
senza confermare, come in `ui_float_field`.

### Velocità

`speed` è l'incremento per pixel. Con `speed = 0` vale `(max - min) / 400`, al
massimo 1: l'intero intervallo si percorre in circa 400 px. Un intervallo molto
ampio (per esempio ±1e6) va trascinato con una velocità esplicita.

Il widget non conosce lo stato di Shift e Ctrl durante il trascinamento: l'input
del frame porta i modificatori solo dentro gli eventi da tastiera. Per un
trascinamento fine o rapido l'applicazione passa una `speed` diversa finché il
tasto è premuto (vedi [l'esempio](#trascinamento-fine-e-rapido-con-shift-e-ctrl)).
Se `speed` cambia a metà gesto, il gesto prosegue dal valore e dalla posizione
correnti, senza salti.

### Aspetto

Il campo usa i colori del tema: `field` e `field_hover` per lo sfondo, `border`
e `accent` per il bordo, `text` per il valore e `text_muted` per le frecce. Con
`theme.paper_panels` usa il pannello di carta, come `ui_float_field`. Il valore
è centrato e tagliato ai bordi del campo; le frecce compaiono solo se il campo è
largo più di 40 px.

`decimals` cambia solo il testo a riposo, non il valore: con `decimals = 2`,
1.23456 viene mostrato come `1.23` e resta 1.23456 nel modello. La modifica
testuale parte sempre dalla forma esatta.

## Errori e limiti

Input non valido segnala `UI_ERROR_ARGUMENT` con `UI_OPERATION_DRAG_FLOAT`
(vedi [errori](UI_ERRORS.md)), non disegna nulla e restituisce un risultato
vuoto. Sono non validi:

- `id` non valido, `font` o `value` nulli;
- `*value`, `min` o `max` non finiti, oppure `min > max`;
- `bounds` con larghezza o altezza non positive o non finite;
- `speed` negativa o non finita, `decimals` fuori da -1..9, `text_scale`
  negativa o non finita.

Ogni widget occupa uno slot degli slider (64) e uno dei campi numerici (96).
Entrambe le tabelle riciclano lo slot visto meno di recente, quindi un pannello
che mostra campi diversi nel tempo non esaurisce lo spazio. Il limite riguarda i
widget disegnati **nello stesso frame**: oltre 64 slider e valori trascinabili
insieme, o oltre 96 campi numerici e valori trascinabili insieme, viene
segnalato `UI_ERROR_LIMIT`.

Non sono previsti, per ora: variante intera nativa, scala logaritmica, formato
personalizzato (unità come `°` o `px`), valori che ricominciano dall'altro
estremo. Gli esempi mostrano come ottenere i primi due casi più comuni dal lato
dell'applicazione.

## Esempi

Gli esempi presuppongono un frame aperto (`ui_begin_frame` o
`ui_begin_frame_input`) e un `Font *font` già caricato.

### Uso minimo

```c
static float roughness = 0.5f;

void draw_roughness(Font *font) {
  UIDragFloatOptions options = { .speed = 0.005f, .decimals = 3 };
  UIDragResult r = ui_drag_float("material/roughness", font,
                                 (UIRect){ 20, 20, 140, 24 },
                                 &roughness, 0.0f, 1.0f, &options);
  if (r.changed) {
    /* roughness è già aggiornato: applicarlo al materiale. */
  }
}
```

### Riga di un pannello proprietà

`ui_property_drag_float` disegna etichetta e campo su una riga del layout, come
le altre `ui_property_*`.

```c
static float light_intensity = 1.0f, light_range = 10.0f;

void draw_light_panel(Font *font, float scale) {
  UIPropertyLayout layout = ui_property_layout_begin(20, 60, 320, scale);
  UIDragFloatOptions intensity = { .speed = 0.01f, .decimals = 2 };
  UIDragFloatOptions range = { .speed = 0.1f, .decimals = 1 };
  ui_property_drag_float(&layout, "light/intensity", font, "Intensità",
                         &light_intensity, 0.0f, 20.0f, &intensity);
  ui_property_drag_float(&layout, "light/range", font, "Raggio",
                         &light_range, 0.0f, 500.0f, &range);
  /* NULL: velocità automatica ((1 - 0) / 400) e forma esatta. */
  static float falloff = 0.5f;
  ui_property_drag_float(&layout, "light/falloff", font, "Attenuazione",
                         &falloff, 0.0f, 1.0f, NULL);
}
```

### Un passo di annullamento per gesto

Un trascinamento cambia il valore in molti frame: va registrato un solo passo,
con il valore che c'era prima del gesto. `drag_started` arriva prima di ogni
cambiamento, quindi il valore in quel frame è ancora quello originale. Le
modifiche da tastiera e da testo arrivano invece come `changed` isolati.

```c
/* Fornita dall'applicazione: registra "target valeva before". */
void undo_push_float(float *target, float before);

static float exposure = 1.0f;
static bool exposure_gesture;

void draw_exposure(Font *font) {
  float before = exposure;
  UIDragFloatOptions options = { .speed = 0.01f, .decimals = 2 };
  UIDragResult r = ui_drag_float("camera/exposure", font, (UIRect){ 20, 100, 160, 24 },
                                 &exposure, -4.0f, 4.0f, &options);
  if (r.drag_started) {
    undo_push_float(&exposure, before);
    exposure_gesture = true;
  } else if (r.changed && !exposure_gesture) {
    undo_push_float(&exposure, before); /* frecce o testo confermato */
  }
  if (r.drag_ended) exposure_gesture = false;
}
```

### Trascinamento fine e rapido con Shift e Ctrl

L'applicazione tiene lo stato dei modificatori leggendo gli stessi eventi da
tastiera che passa alla UI, compresi i rilasci, e sceglie la velocità. Con
GraphicsApp gli eventi del frame sono in `input_keyboard_events()`; un backend
indipendente li ha già, perché li passa in `UIFrameInput.events`.

```c
typedef struct { bool shift, control; } Modifiers;

/* Da chiamare una volta per frame con gli eventi del frame. */
void modifiers_update(Modifiers *m, const InputKeyEvent *events, size_t count,
                      bool focus_lost) {
  if (focus_lost) { *m = (Modifiers){ 0 }; return; } /* rilasci persi */
  for (size_t i = 0; i < count; ++i) {
    const InputKeyEvent *e = &events[i];
    if (e->kind != INPUT_KEY) continue;
    bool down = e->action != PLATFORM_RELEASE;
    if (e->key == PLATFORM_KEY_LEFT_SHIFT || e->key == PLATFORM_KEY_RIGHT_SHIFT)
      m->shift = down;
    if (e->key == PLATFORM_KEY_LEFT_CONTROL || e->key == PLATFORM_KEY_RIGHT_CONTROL)
      m->control = down;
  }
}

static float position_x;

void draw_position(Font *font, const Modifiers *m) {
  float speed = 0.05f;
  if (m->shift) speed *= 0.1f;   /* fine */
  if (m->control) speed *= 10.0f; /* rapido */
  UIDragFloatOptions options = { .speed = speed, .decimals = 2 };
  ui_drag_float("transform/x", font, (UIRect){ 20, 140, 120, 24 },
                &position_x, -1000.0f, 1000.0f, &options);
}
```

Con GraphicsApp, nel callback di disegno:

<!-- esempio: non compilato -->
```c
size_t count;
const InputKeyEvent *events = input_keyboard_events(&count);
modifiers_update(&modifiers, events, count, input_keyboard_focus_lost());
```

Tenere separati gli stati destro e sinistro non serve: rilasciare uno dei due
mentre l'altro è premuto è un caso raro, e al massimo rende il trascinamento
normale finché non si preme di nuovo.

### Vettore a tre componenti

Tre campi affiancati su una riga, con id distinti per componente.

```c
typedef struct { float x, y, z; } Float3;
static Float3 position = { 0, 1, 0 };

bool draw_float3(UIPropertyLayout *layout, const char *id, Font *font,
                 const char *label, Float3 *v, float min, float max) {
  float y = ui_property_layout_next_row(layout);
  ui_property_label(layout, font, label, y);
  float gap = 4.0f * layout->scale;
  float x = layout->x + layout->label_width;
  float w = (layout->width - layout->label_width - gap * 2) / 3.0f;
  float *components[3] = { &v->x, &v->y, &v->z };
  const char *names[3] = { "x", "y", "z" };
  UIDragFloatOptions options = { .speed = 0.01f, .decimals = 2,
                                 .text_scale = 14.0f * layout->scale };
  bool changed = false;
  for (int i = 0; i < 3; ++i) {
    char component_id[128];
    snprintf(component_id, sizeof component_id, "%s/%s", id, names[i]);
    UIRect bounds = { x + i * (w + gap), y, w, layout->row_height };
    changed |= ui_drag_float(ui_scoped_id(component_id), font, bounds,
                             components[i], min, max, &options).changed;
  }
  return changed;
}

void draw_transform(Font *font, float scale) {
  UIPropertyLayout layout = ui_property_layout_begin(20, 200, 360, scale);
  draw_float3(&layout, "transform/position", font, "Posizione", &position,
              -1000.0f, 1000.0f);
}
```

### Valore intero

Si trascina una copia in virgola mobile e si arrotonda. Poiché il widget calcola
dal valore alla pressione, il trascinamento lento funziona anche se ogni frame
riceve il valore già arrotondato.

```c
static int sample_count = 16;

void draw_samples(Font *font) {
  float as_float = (float)sample_count;
  UIDragFloatOptions options = { .speed = 0.1f, .decimals = 0 }; /* 10 px per unità */
  UIDragResult r = ui_drag_float("render/samples", font, (UIRect){ 20, 240, 100, 24 },
                                 &as_float, 1.0f, 256.0f, &options);
  if (r.changed) sample_count = (int)lroundf(as_float);
}
```

### Unità diverse dal modello

Il widget lavora nell'unità mostrata; la conversione resta all'applicazione.
Qui il modello è in radianti e il campo in gradi.

```c
static float yaw_radians;

void draw_yaw(Font *font) {
  const float to_degrees = 57.29577951f;
  float degrees = yaw_radians * to_degrees;
  UIDragFloatOptions options = { .speed = 0.5f, .decimals = 1 };
  if (ui_drag_float("camera/yaw", font, (UIRect){ 20, 280, 120, 24 },
                    &degrees, -180.0f, 180.0f, &options).changed)
    yaw_radians = degrees / to_degrees;
}
```

## Verifiche

`tests/ui_drag_float_test.c` copre soglia, calcolo senza deriva, limiti, cambio
di velocità a metà gesto, clic e Invio per scrivere, sostituzione del valore
alla digitazione, Esc, passi da tastiera con modificatori, valori predefiniti,
decimali, riga proprietà e input non valido. Gli esempi di questa pagina vengono
estratti da `tools/extract_doc_examples.py`, compilati ed eseguiti da
`tests/ui_drag_float_doc_test.c` (`make test-ui-doc-examples`, parte di
`make test`). Un blocco preceduto da `<!-- esempio: non compilato -->` è
escluso.
L'esempio "Esposizione" nella scena di riferimento (Componenti, primo tab)
permette la prova a schermo.
