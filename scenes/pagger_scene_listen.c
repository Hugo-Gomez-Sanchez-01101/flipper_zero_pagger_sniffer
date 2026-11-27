#include "../pagger_sniffer.h"
#include "pagger_scene.h"

static void pagger_scene_listen_redraw(PaggerApp* app) {
    const PaggerModel* m = &pagger_models[app->model];
    Widget* w = app->widget;
    widget_reset(w);

    furi_string_printf(app->tmp, "Escuchando %s", m->short_name);
    widget_add_string_element(w, 64, 2, AlignCenter, AlignTop, FontPrimary, furi_string_get_cstr(app->tmp));

    furi_string_printf(
        app->tmp,
        "%lu.%02lu MHz  %s",
        (unsigned long)(m->frequency / 1000000),
        (unsigned long)(m->frequency / 10000 % 100),
        pagger_rx_is_external(app->rx) ? "EXT" : "INT");
    widget_add_string_element(w, 64, 15, AlignCenter, AlignTop, FontSecondary, furi_string_get_cstr(app->tmp));

    furi_string_printf(app->tmp, "Capturados: %u", app->capture_count);
    widget_add_string_element(w, 64, 28, AlignCenter, AlignTop, FontPrimary, furi_string_get_cstr(app->tmp));

    if(app->capture_count > 0) {
        PaggerCapture* c = &app->captures[app->capture_count - 1];
        const char* act = pagger_action_name(app->model, c->fields.pager, c->fields.action);
        furi_string_printf(
            app->tmp,
            "Ultimo: est %lu pag %lu %s",
            (unsigned long)c->fields.station,
            (unsigned long)c->fields.pager,
            act ? act : "?");
        widget_add_string_element(
            w, 64, 42, AlignCenter, AlignTop, FontSecondary, furi_string_get_cstr(app->tmp));
    }

    widget_add_string_element(
        w, 64, 55, AlignCenter, AlignTop, FontSecondary, "Atras: ver lista");
}

void pagger_scene_listen_on_enter(void* context) {
    PaggerApp* app = context;
    pagger_scene_listen_redraw(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, PaggerViewWidget);
    pagger_rx_start(app->rx, app->model);
}

bool pagger_scene_listen_on_event(void* context, SceneManagerEvent event) {
    PaggerApp* app = context;
    if(event.type == SceneManagerEventTypeTick) {
        uint8_t added = pagger_app_drain_queue(app);
        if(added > 0) {
            notification_message(app->notifications, &sequence_blink_green_10);
            notification_message(app->notifications, &sequence_single_vibro);
            pagger_scene_listen_redraw(app);
        }
        return true;
    } else if(event.type == SceneManagerEventTypeBack) {
        pagger_rx_stop(app->rx);
        scene_manager_next_scene(app->scene_manager, PaggerSceneCaptured);
        return true;
    }
    return false;
}

void pagger_scene_listen_on_exit(void* context) {
    PaggerApp* app = context;
    pagger_rx_stop(app->rx);
    widget_reset(app->widget);
}
