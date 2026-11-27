#include "../pagger_sniffer.h"
#include "../pagger_sub.h"
#include "pagger_scene.h"

enum {
    ItemRing = 0, // generar .sub para que suene (accion de llamada)
    ItemAsCaptured, // generar .sub con la accion capturada tal cual
    ItemSpecial, // turn-off / desync de toda la estacion
};

static void pagger_scene_pager_menu_cb(void* context, uint32_t index) {
    PaggerApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void pagger_scene_pager_menu_on_enter(void* context) {
    PaggerApp* app = context;
    Submenu* submenu = app->submenu;
    submenu_reset(submenu);

    PaggerCapture* c = &app->captures[app->selected_capture];
    furi_string_printf(
        app->tmp,
        "est %lu pag %lu",
        (unsigned long)c->fields.station,
        (unsigned long)c->fields.pager);
    submenu_set_header(submenu, furi_string_get_cstr(app->tmp));

    submenu_add_item(submenu, "Hacer sonar (.sub)", ItemRing, pagger_scene_pager_menu_cb, app);
    submenu_add_item(
        submenu, "Guardar tal cual (.sub)", ItemAsCaptured, pagger_scene_pager_menu_cb, app);

    furi_string_printf(app->tmp, "%s estacion (.sub)", pagger_models[app->model].special_name);
    submenu_add_item(submenu, furi_string_get_cstr(app->tmp), ItemSpecial, pagger_scene_pager_menu_cb, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, PaggerViewSubmenu);
}

bool pagger_scene_pager_menu_on_event(void* context, SceneManagerEvent event) {
    PaggerApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) return false;

    PaggerCapture* c = &app->captures[app->selected_capture];
    const PaggerModel* m = &pagger_models[app->model];
    bool ok = false;

    switch(event.event) {
    case ItemRing:
        ok = pagger_sub_write_key(
            app->storage, app->model, c->fields.station, c->fields.pager, m->call_action, NULL,
            app->last_path);
        break;
    case ItemAsCaptured:
        ok = pagger_sub_write_key(
            app->storage, app->model, c->fields.station, c->fields.pager, c->fields.action, NULL,
            app->last_path);
        break;
    case ItemSpecial:
        ok = pagger_sub_write_key(
            app->storage, app->model, c->fields.station, m->special_pager, m->special_action,
            m->special_suffix, app->last_path);
        break;
    default:
        return false;
    }

    app->last_save_ok = ok;
    scene_manager_next_scene(app->scene_manager, PaggerSceneResult);
    return true;
}

void pagger_scene_pager_menu_on_exit(void* context) {
    PaggerApp* app = context;
    submenu_reset(app->submenu);
}
