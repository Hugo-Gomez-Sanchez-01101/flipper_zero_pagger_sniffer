#include "pagger_scene.h"

// Arrays de punteros a funcion generados a partir de la config

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
void (*const pagger_scene_on_enter_handlers[])(void*) = {
#include "pagger_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
bool (*const pagger_scene_on_event_handlers[])(void* context, SceneManagerEvent event) = {
#include "pagger_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
void (*const pagger_scene_on_exit_handlers[])(void* context) = {
#include "pagger_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers pagger_scene_handlers = {
    .on_enter_handlers = pagger_scene_on_enter_handlers,
    .on_event_handlers = pagger_scene_on_event_handlers,
    .on_exit_handlers = pagger_scene_on_exit_handlers,
    .scene_num = PaggerSceneNum,
};
