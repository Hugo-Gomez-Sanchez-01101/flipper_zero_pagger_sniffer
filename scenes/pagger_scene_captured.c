#include "../pagger_sniffer.h"
#include "pagger_scene.h"

#define ITEM_LISTEN_AGAIN 1000

static void pagger_scene_captured_cb(void* context, uint32_t index) {
    PaggerApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void pagger_scene_captured_on_enter(void* context) {
    PaggerApp* app = context;
    Submenu* submenu = app->submenu;
    submenu_reset(submenu);

    furi_string_printf(app->tmp, "Capturas %s (%u)", pagger_models[app->model].short_name, app->capture_count);
    submenu_set_header(submenu, furi_string_get_cstr(app->tmp));

    for(uint8_t i = 0; i < app->capture_count; i++) {
        PaggerCapture* c = &app->captures[i];
        const char* act = pagger_action_name(app->model, c->fields.pager, c->fields.action);
        FuriString* label = furi_string_alloc_printf(
            "est %lu  pag %lu  %s",
            (unsigned long)c->fields.station,
            (unsigned long)c->fields.pager,
            act ? act : "?");
        submenu_add_item(submenu, furi_string_get_cstr(label), i, pagger_scene_captured_cb, app);
        furi_string_free(label);
    }

    submenu_add_item(
        submenu, "<< Seguir escuchando", ITEM_LISTEN_AGAIN, pagger_scene_captured_cb, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, PaggerViewSubmenu);
}

bool pagger_scene_captured_on_event(void* context, SceneManagerEvent event) {
    PaggerApp* app = context;
    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == ITEM_LISTEN_AGAIN) {
            scene_manager_next_scene(app->scene_manager, PaggerSceneListen);
            return true;
        } else if(event.event < app->capture_count) {
            app->selected_capture = event.event;
            scene_manager_next_scene(app->scene_manager, PaggerScenePagerMenu);
            return true;
        }
    } else if(event.type == SceneManagerEventTypeBack) {
        scene_manager_search_and_switch_to_previous_scene(app->scene_manager, PaggerSceneStart);
        return true;
    }
    return false;
}

void pagger_scene_captured_on_exit(void* context) {
    PaggerApp* app = context;
    submenu_reset(app->submenu);
}
