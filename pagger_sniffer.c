#include "pagger_sniffer.h"
#include "scenes/pagger_scene.h"
#include <string.h>

#define TAG "PaggerSniffer"

uint8_t pagger_app_drain_queue(PaggerApp* app) {
    PaggerRawCapture raw;
    uint8_t added = 0;
    while(furi_message_queue_get(app->rx_queue, &raw, 0) == FuriStatusOk) {
        // Solo nos interesa el protocolo del modelo seleccionado.
        const char* want = pagger_models[app->model].protocol;
        if(strcmp(raw.protocol, want) != 0) continue;

        uint32_t key24 = (uint32_t)(raw.key & 0xFFFFFF);
        PaggerFields f = pagger_decode(app->model, raw.key);

        // Rechaza valores imposibles para el modelo (ruido / otro protocolo).
        if(f.station > pagger_models[app->model].station_max) continue;

        // Deduplica por clave.
        bool dup = false;
        for(uint8_t i = 0; i < app->capture_count; i++) {
            if(app->captures[i].key24 == key24) {
                dup = true;
                break;
            }
        }
        if(dup) continue;

        if(app->capture_count < PAGGER_MAX_CAPTURES) {
            app->captures[app->capture_count].key24 = key24;
            app->captures[app->capture_count].fields = f;
            app->capture_count++;
            added++;
        }
    }
    return added;
}

static bool pagger_custom_event_callback(void* context, uint32_t event) {
    PaggerApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool pagger_back_event_callback(void* context) {
    PaggerApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static void pagger_tick_event_callback(void* context) {
    PaggerApp* app = context;
    scene_manager_handle_tick_event(app->scene_manager);
}

static PaggerApp* pagger_app_alloc(void) {
    PaggerApp* app = malloc(sizeof(PaggerApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->storage = furi_record_open(RECORD_STORAGE);

    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&pagger_scene_handlers, app);

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(
        app->view_dispatcher, pagger_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, pagger_back_event_callback);
    view_dispatcher_set_tick_event_callback(
        app->view_dispatcher, pagger_tick_event_callback, 250);

    app->submenu = submenu_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, PaggerViewSubmenu, submenu_get_view(app->submenu));
    app->widget = widget_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, PaggerViewWidget, widget_get_view(app->widget));
    app->popup = popup_alloc();
    view_dispatcher_add_view(app->view_dispatcher, PaggerViewPopup, popup_get_view(app->popup));

    app->rx_queue = furi_message_queue_alloc(32, sizeof(PaggerRawCapture));
    app->rx = pagger_rx_alloc(app->rx_queue);

    app->model = PaggerModelT119;
    app->capture_count = 0;
    app->selected_capture = -1;
    app->last_new_count = 0;
    app->tmp = furi_string_alloc();
    app->last_path = furi_string_alloc();
    app->last_save_ok = false;

    view_dispatcher_attach_to_gui(
        app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    return app;
}

static void pagger_app_free(PaggerApp* app) {
    pagger_rx_free(app->rx);
    furi_message_queue_free(app->rx_queue);

    view_dispatcher_remove_view(app->view_dispatcher, PaggerViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, PaggerViewWidget);
    view_dispatcher_remove_view(app->view_dispatcher, PaggerViewPopup);
    submenu_free(app->submenu);
    widget_free(app->widget);
    popup_free(app->popup);

    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->view_dispatcher);

    furi_string_free(app->tmp);
    furi_string_free(app->last_path);

    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    free(app);
}

int32_t pagger_sniffer_app(void* p) {
    UNUSED(p);
    PaggerApp* app = pagger_app_alloc();

    scene_manager_next_scene(app->scene_manager, PaggerSceneStart);
    view_dispatcher_run(app->view_dispatcher);

    pagger_app_free(app);
    return 0;
}
