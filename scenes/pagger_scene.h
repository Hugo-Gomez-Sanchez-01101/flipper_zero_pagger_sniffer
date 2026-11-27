#pragma once

#include <gui/scene_manager.h>

// Enumeracion de escenas
#define ADD_SCENE(prefix, name, id) PaggerScene##id,
typedef enum {
#include "pagger_scene_config.h"
    PaggerSceneNum,
} PaggerScene;
#undef ADD_SCENE

extern const SceneManagerHandlers pagger_scene_handlers;

// Prototipos de los manejadores de cada escena
#define ADD_SCENE(prefix, name, id)                                              \
    void prefix##_scene_##name##_on_enter(void* context);                        \
    bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event); \
    void prefix##_scene_##name##_on_exit(void* context);
#include "pagger_scene_config.h"
#undef ADD_SCENE
