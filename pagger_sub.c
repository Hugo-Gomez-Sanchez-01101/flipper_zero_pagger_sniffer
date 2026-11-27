#include "pagger_sub.h"
#include <flipper_format/flipper_format.h>

#define TAG "PaggerSub"

bool pagger_sub_write_key(
    Storage* storage,
    PaggerModelId model,
    uint32_t station,
    uint32_t pager,
    uint32_t action,
    const char* suffix,
    FuriString* out_path) {
    furi_assert(storage);
    const PaggerModel* m = &pagger_models[model];

    // Asegura que existe la carpeta del modelo.
    FuriString* dir = furi_string_alloc_printf("%s/%s", PAGGER_SUB_BASE_DIR, m->dir);
    storage_simply_mkdir(storage, PAGGER_SUB_BASE_DIR);
    storage_simply_mkdir(storage, furi_string_get_cstr(dir));

    // Nombre del fichero, imitando a Pagger.
    FuriString* name = furi_string_alloc();
    if(suffix) {
        furi_string_printf(name, "%lu-%s", (unsigned long)station, suffix);
    } else if(m->action_in_filename) {
        furi_string_printf(
            name,
            "%lu-%lu-%lu",
            (unsigned long)station,
            (unsigned long)pager,
            (unsigned long)action);
    } else {
        furi_string_printf(name, "%lu-%lu", (unsigned long)station, (unsigned long)pager);
    }

    furi_string_printf(out_path, "%s/%s.sub", furi_string_get_cstr(dir), furi_string_get_cstr(name));
    furi_string_free(dir);
    furi_string_free(name);

    uint32_t key24 = pagger_encode(model, station, pager, action);

    // Clave de 8 bytes, big-endian, igual que serializa el firmware.
    uint8_t key_data[8] = {0};
    for(size_t i = 0; i < 8; i++) {
        key_data[7 - i] = (uint8_t)((key24 >> (i * 8)) & 0xFF);
    }

    bool ok = false;
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    do {
        if(!flipper_format_file_open_always(ff, furi_string_get_cstr(out_path))) break;
        if(!flipper_format_write_header_cstr(ff, "Flipper SubGhz Key File", 1)) break;
        if(!flipper_format_write_uint32(ff, "Frequency", &m->frequency, 1)) break;
        if(!flipper_format_write_string_cstr(ff, "Preset", "FuriHalSubGhzPresetOok650Async")) break;
        if(!flipper_format_write_string_cstr(ff, "Protocol", m->protocol)) break;
        uint32_t bit = m->bits;
        if(!flipper_format_write_uint32(ff, "Bit", &bit, 1)) break;
        if(!flipper_format_write_hex(ff, "Key", key_data, sizeof(key_data))) break;
        uint32_t te = m->te_default;
        if(!flipper_format_write_uint32(ff, "TE", &te, 1)) break;
        ok = true;
    } while(false);

    flipper_format_free(ff);
    if(!ok) {
        FURI_LOG_E(TAG, "No se pudo escribir %s", furi_string_get_cstr(out_path));
    }
    return ok;
}
