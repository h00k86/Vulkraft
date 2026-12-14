/**
 * @file app/resources.h
 * @brief Percorsi di font e shader caricati da app_init().
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct APP APP;

/** @addtogroup app
 *  @{ */

/**
 * @brief File di font e shader; campi NULL o zero scelgono i valori predefiniti del repository.
 *
 * I nomi relativi sono risolti sotto @c root_directory; una radice relativa è
 * relativa alla cartella dell'eseguibile, mai a quella di lavoro. I nomi
 * assoluti ignorano la radice. Le stringhe sono in prestito e devono restare
 * valide e invariate fino a app_shutdown().
 */
typedef struct {
    const char *root_directory;  ///< Cartella delle risorse.
    const char *font_metadata;   ///< Metadati del font (JSON di msdf-atlas-gen).
    const char *font_atlas;      ///< Immagine dell'atlante del font.
    const char *vertex_shader;   ///< Vertex shader SPIR-V.
    const char *fragment_shader; ///< Fragment shader SPIR-V.
    /** @{ Dimensioni dell'atlante in pixel; 0 = 1024. */
    uint32_t atlas_width, atlas_height;
    /** @} */
} AppResources;

/** @brief Risorsa di cui chiedere il percorso con app_resource_path(). */
typedef enum {
    APP_RESOURCE_FONT_METADATA,
    APP_RESOURCE_FONT_ATLAS,
    APP_RESOURCE_VERTEX_SHADER,
    APP_RESOURCE_FRAGMENT_SHADER
} AppResource;

/**
 * @brief Calcola il percorso di una risorsa, senza aprirla.
 * @param app Applicazione, con le risorse configurate.
 * @param resource Risorsa.
 * @param out Riceve il percorso; in caso di errore viene svuotato.
 * @param out_size Capacità di @p out.
 * @return false per stringhe vuote, risorsa sconosciuta o percorso troncato.
 */
bool app_resource_path(const APP *app, AppResource resource,
                       char *out, size_t out_size);

/** @} */
