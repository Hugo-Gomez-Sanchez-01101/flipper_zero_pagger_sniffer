#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/submenu.h>
#include <gui/modules/widget.h>
#include <gui/modules/popup.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

#include "pagger_models.h"
#include "pagger_rx.h"

#define PAGGER_MAX_CAPTURES 64

typedef struct {
    uint32_t key24; // clave de 24 bits
    PaggerFields fields; // campos decodificados
} PaggerCapture;

typedef enum {
    PaggerViewSubmenu,
    PaggerViewWidget,
    PaggerViewPopup,
} PaggerViewId;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    NotificationApp* notifications;
    Storage* storage;

    Submenu* submenu;
    Widget* widget;
    Popup* popup;

    PaggerRx* rx;
    FuriMessageQueue* rx_queue; // PaggerRawCapture desde el worker

    PaggerModelId model; // modelo seleccionado
    PaggerCapture captures[PAGGER_MAX_CAPTURES];
    uint8_t capture_count;
    int16_t selected_capture; // indice elegido en la lista
    uint32_t last_new_count; // para refrescar la vista de escucha

    FuriString* tmp; // cadena reutilizable
    FuriString* last_path; // ruta del ultimo .sub generado
    bool last_save_ok; // resultado del ultimo guardado
} PaggerApp;

/* Drena la cola del worker a la lista de capturas. Devuelve nº de nuevas. */
uint8_t pagger_app_drain_queue(PaggerApp* app);
