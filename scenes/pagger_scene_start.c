#include "../pagger_sniffer.h"
#include "pagger_scene.h"

static void pagger_scene_start_submenu_cb(void* context, uint32_t index) {
    PaggerApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void pagger_scene_start_on_enter(void* context) {
    PaggerApp* app = context;
    Submenu* submenu = app->submenu;
    submenu_reset(submenu);
    submenu_set_header(submenu, "Elige modelo y escucha");

    for(uint32_t i = 0; i < PaggerModelCount; i++) {
        submenu_add_item(
            submenu, pagger_models[i].name, i, pagger_scene_start_submenu_cb, app);
    }

    submenu_set_selected_item(submenu, app->model);
    view_dispatcher_switch_to_view(app->view_dispatcher, PaggerViewSubmenu);
}

bool pagger_scene_start_on_event(void* context, SceneManagerEvent event) {
    PaggerApp* app = context;
    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event < PaggerModelCount) {
            app->model = event.event;
            // Nueva sesion de capturas al elegir modelo.
            app->capture_count = 0;
            app->selected_capture = -1;
            scene_manager_next_scene(app->scene_manager, PaggerSceneListen);
            return true;
        }
    }
    return false;
}

void pagger_scene_start_on_exit(void* context) {
    PaggerApp* app = context;
    submenu_reset(app->submenu);
}
