/**
 * @file app/application.h
 * @brief GraphicsApp: finestra, grafica Vulkan, input e UI coordinati da una struttura APP.
 *
 * Ciclo di vita: azzerare APP, impostare titolo e video, app_init(), app_run()
 * con una callback di disegno, app_shutdown(). Il framework supporta una sola
 * applicazione attiva alla volta; tutte le funzioni vanno chiamate dal thread
 * principale.
 * @see @ref hello_box.c "Esempio minimo"
 */
#pragma once
#include "render/gfx.h"
#include "render/font.h"
#include "app/resources.h"
#include <stdbool.h>
/** @brief Finestra della piattaforma (opaca). */
typedef struct PlatformWindow PlatformWindow;
typedef struct UIContext UIContext;

/** @defgroup app GraphicsApp
 *  @brief Ciclo di vita dell'applicazione e del suo frame.
 *  @{ */

/** @brief Larghezza del canvas virtuale (dimensione logica della finestra), aggiornata dal framework. */
extern float g_virtualWidth;
/** @brief Altezza del canvas virtuale, aggiornata dal framework. */
extern float g_virtualHeight;
/** @brief Larghezza corrente del canvas, in pixel virtuali. */
#define VIRTUAL_W g_virtualWidth
/** @brief Altezza corrente del canvas, in pixel virtuali. */
#define VIRTUAL_H g_virtualHeight
/** @brief Limite inferiore della profondità del mondo. */
#define WORLD_Z_MIN -1000.0f
/** @brief Limite superiore della profondità del mondo. */
#define WORLD_Z_MAX 1000.0f
/** @brief Modalità della finestra. */
typedef enum {
  WINDOW_MODE_WINDOWED,   ///< Finestra normale.
  WINDOW_MODE_FULLSCREEN, ///< Schermo intero esclusivo.
  WINDOW_MODE_BORDERLESS  ///< Finestra senza bordi grande quanto lo schermo.
} WindowMode;
/** @brief Impostazioni video. */
typedef struct {
  /** @{ Dimensioni iniziali della finestra; 0 = 1280 × 800. */
  int width, height;
  /** @} */
  WindowMode window_mode; ///< Modalità della finestra.
} VideoSettings;
/** @brief Impostazioni dell'applicazione, da compilare prima di app_init(). */
typedef struct {
  VideoSettings video; ///< Impostazioni video.
} AppSettings;
/** @brief Risorse di disegno create da app_init(). */
typedef struct {
    RendererGpu *gpu;        ///< Risorse GPU (uso interno).
    CameraData camera_data;  ///< Dati della camera inviati agli shader.
    Font font;               ///< Font predefinito: passare @c &app->renderer.font ai widget.
} Renderer;
/** @brief Categoria di errore dell'applicazione. */
typedef enum { APP_ERROR_NONE, APP_ERROR_STATE, APP_ERROR_MEMORY,
               APP_ERROR_WINDOW, APP_ERROR_GRAPHICS, APP_ERROR_RESOURCE } AppErrorCode;
/** @brief Errore dell'applicazione; controllarlo dopo app_init() e dopo il ciclo. */
typedef struct {
  AppErrorCode code;  ///< Categoria; APP_ERROR_NONE se tutto è andato bene.
  const char *stage;  ///< Fase fallita: testo statico, da non liberare.
} AppError;
/**
 * @brief Stato dell'applicazione, posseduto dal chiamante.
 *
 * Inizializzare a zero. Un'inizializzazione fallita può essere ripetuta dopo
 * averne corretto la causa (e dopo app_shutdown()).
 */
typedef struct APP {
    AppError error;           ///< Primo errore; vedi AppError.
    bool initialized;         ///< app_init() è riuscita.
    bool running;             ///< Il ciclo è attivo. Gestito dal framework: non modificare.
    PlatformWindow *window;   ///< Finestra.
    UIContext *ui;            ///< Contesto UI, posseduto da APP e distrutto prima della grafica.
    const char *title;        ///< Titolo della finestra; impostarlo prima di app_init().
    bool framebuffer_resized; ///< La finestra è stata ridimensionata (uso interno).
    VulkanContext *context;   ///< Contesto Vulkan (uso interno).
    Renderer renderer;        ///< Risorse di disegno; contiene il font predefinito.
    AppSettings settings;     ///< Impostazioni; compilarle prima di app_init().
    AppResources resources;   ///< Percorsi di font e shader; vedi app/resources.h.
    struct {
      float dt;        ///< Secondi dal frame precedente (al massimo 0,25).
      float totalTime; ///< Secondi dall'avvio del ciclo.
    } time;                   ///< Tempo del frame.
} APP;
/**
 * @brief Crea finestra, contesto Vulkan, font e contesto UI.
 * @param app Struttura azzerata, con titolo, impostazioni e risorse già compilati.
 * @return true se tutto è pronto. Anche dopo false chiamare app_shutdown();
 *         non richiamare app_init() su un'applicazione ancora inizializzata.
 */
bool app_init(APP *app);
/**
 * @brief Rilascia UI, input e grafica. Non libera la struttura APP.
 *
 * Tollera un'inizializzazione parziale e chiamate ripetute.
 * @param app Applicazione.
 */
void app_shutdown(APP *app);
/** @brief Callback di app_run(), chiamate sul thread principale. */
typedef struct {
    /** Obbligatoria: disegna il frame. La UI è già aperta (ui_begin_frame()) e
     *  viene chiusa dopo il ritorno, con i dropdown disegnati sopra. */
    void (*draw)(APP *app, void *user_data);
    /** Opzionale: richiesta di chiusura. Restituire false per rimandarla (per
     *  esempio per chiedere di salvare); NULL accetta sempre. */
    bool (*close_requested)(APP *app, void *user_data);
} AppCallbacks;
/**
 * @brief Esegue il ciclo dei frame fino alla chiusura o a un errore fatale.
 *
 * Le callback non devono distruggere APP né avviare un altro ciclo. Al ritorno
 * controllare @c app->error, poi chiamare app_shutdown().
 * @param app Applicazione inizializzata.
 * @param callbacks Callback, copiate all'ingresso.
 * @param user_data Passato alle callback; deve restare valido fino al ritorno.
 */
void app_run(APP *app, const AppCallbacks *callbacks, void *user_data);
/**
 * @brief Chiede la chiusura, gestita fuori dal frame UI da @c close_requested.
 *
 * La stessa regola vale per la chiusura della finestra da parte dell'utente.
 * @param app Applicazione.
 */
void app_request_close(APP *app);
/**
 * @brief Variante storica di app_run() che chiama la funzione app_draw() dell'eseguibile.
 * @param app Applicazione inizializzata.
 * @deprecated Usare app_run().
 */
void app_loop(APP *app);
/**
 * @brief Callback di disegno usata da app_loop(), definita dall'eseguibile.
 * @param app Applicazione.
 * @deprecated Con app_run() non serve definirla.
 */
void app_draw(APP *app);

/** @} */
