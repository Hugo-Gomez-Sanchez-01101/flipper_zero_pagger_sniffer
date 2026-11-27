#pragma once

#include "pagger_models.h"
#include <storage/storage.h>

#define PAGGER_SUB_BASE_DIR EXT_PATH("subghz/pagger")

/*
 * Escribe un fichero .sub de tipo "Key File" compatible con la app Sub-GHz del
 * Flipper, con el mismo formato que generan las webs de Pagger.
 *
 * out_path se rellena con la ruta completa del fichero creado.
 * Devuelve true si el fichero se escribio correctamente.
 */
bool pagger_sub_write_key(
    Storage* storage,
    PaggerModelId model,
    uint32_t station,
    uint32_t pager,
    uint32_t action,
    const char* suffix, // texto extra para el nombre (p.ej. "turnoff"), o NULL
    FuriString* out_path);
