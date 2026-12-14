/**
 * @file ui/version.h
 * @brief Versione dell'SDK UI.
 *
 * Unica fonte della versione: CMake e i pacchetti leggono queste definizioni.
 * Per le regole di compatibilità vedi docs/UI_COMPATIBILITY.md.
 */
#pragma once

/** @brief Versione maggiore: cambia con modifiche incompatibili. */
#define UI_VERSION_MAJOR 0
/** @brief Versione minore: cambia con aggiunte all'API pubblica. */
#define UI_VERSION_MINOR 11
/** @brief Versione di correzione. */
#define UI_VERSION_PATCH 0

/** @cond INTERNAL */
#define UI_VERSION_DETAIL_STRINGIFY_(value) #value
#define UI_VERSION_DETAIL_STRINGIFY(value) UI_VERSION_DETAIL_STRINGIFY_(value)
/** @endcond */
/** @brief Versione degli header come stringa "MAJOR.MINOR.PATCH". */
#define UI_VERSION_STRING UI_VERSION_DETAIL_STRINGIFY(UI_VERSION_MAJOR) "." \
                          UI_VERSION_DETAIL_STRINGIFY(UI_VERSION_MINOR) "." \
                          UI_VERSION_DETAIL_STRINGIFY(UI_VERSION_PATCH)

/**
 * @brief Versione della libreria collegata, indipendente dagli header usati in compilazione.
 *
 * Confrontarla con #UI_VERSION_STRING rileva header e libreria di versioni diverse.
 * @return Una stringa statica; non richiede contesto, backend o allocazioni.
 */
const char *ui_version_string(void);
