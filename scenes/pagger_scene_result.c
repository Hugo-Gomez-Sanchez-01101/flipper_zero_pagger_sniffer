#include "../pagger_sniffer.h"
#include "pagger_scene.h"
#include <string.h>

static void pagger_scene_result_popup_cb(void* context) {
    PaggerApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, 0);
}

void pagger_scene_result_on_enter(void* context) {
    PaggerApp* app = context;
    Popup* popup = app->popup;
    popup_reset(popup);

    if(app->last_save_ok) {
        // Muestra solo el nombre del fichero y la carpeta del modelo.
        const char* path = furi_string_get_cstr(app->last_path);
        const char* slash = strrchr(path, '/');
        const char* fname = slash ? slash + 1 : path;
        popup_set_header(popup, "Guardado", 64, 6, AlignCenter, AlignTop);
        furi_string_printf(
            app->tmp, "%s\nen subghz/pagger/%s", fname, pagger_models[app->model].dir);
        popup_set_text(
            popup, furi_string_get_cstr(app->tmp), 64, 24, AlignCenter, AlignTop);
    } else {
        popup_set_header(popup, "Error", 64, 20, AlignCenter, AlignTop);
        popup_set_text(popup, "No se pudo guardar", 64, 36, AlignCenter, AlignTop);
    }

    popup_set_callback(popup, pagger_scene_result_popup_cb);
    popup_set_context(popup, app);
    popup_set_timeout(popup, 2500);
    popup_enable_timeout(popup);

    view_dispatcher_switch_to_view(app->view_dispatcher, PaggerViewPopup);
}

bool pagger_scene_result_on_event(void* context, SceneManagerEvent event) {
    PaggerApp* app = context;
    if(event.type == SceneManagerEventTypeCustom || event.type == SceneManagerEventTypeBack) {
        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, PaggerSceneCaptured);
        return true;
    }
    return false;
}

void pagger_scene_result_on_exit(void* context) {
    PaggerApp* app = context;
    popup_reset(app->popup);
}
