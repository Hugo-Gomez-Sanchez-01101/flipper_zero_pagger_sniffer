#include "pagger_rx.h"

#include <lib/subghz/subghz_worker.h>
#include <lib/subghz/receiver.h>
#include <lib/subghz/environment.h>
#include <lib/subghz/devices/devices.h>
#include <lib/subghz/devices/cc1101_int/cc1101_int_interconnect.h>
#include <applications/drivers/subghz/cc1101_ext/cc1101_ext_interconnect.h>
#include <lib/subghz/subghz_protocol_registry.h>
#include <lib/subghz/types.h>
#include <flipper_format/flipper_format.h>
#include <flipper_format/flipper_format_i.h>

#define TAG "PaggerRx"

struct PaggerRx {
    FuriMessageQueue* out_queue; // destino de las PaggerRawCapture
    SubGhzWorker* worker;
    SubGhzEnvironment* environment;
    SubGhzReceiver* receiver;
    const SubGhzDevice* device;
    SubGhzRadioPreset* preset;
    bool running;
    bool external;
};

// --- Carga del radio: externo si esta conectado, interno si no ---

static bool pagger_rx_ext_connected(void) {
    bool connected = false;
    bool otg = furi_hal_power_is_otg_enabled();
    if(!otg) {
        uint8_t tries = 0;
        while(!furi_hal_power_is_otg_enabled() && tries++ < 5) {
            furi_hal_power_enable_otg();
            furi_delay_ms(10);
        }
    }
    const SubGhzDevice* dev = subghz_devices_get_by_name(SUBGHZ_DEVICE_CC1101_EXT_NAME);
    if(dev) connected = subghz_devices_is_connect(dev);
    if(!otg && furi_hal_power_is_otg_enabled()) furi_hal_power_disable_otg();
    return connected;
}

PaggerRx* pagger_rx_alloc(FuriMessageQueue* out_queue) {
    PaggerRx* rx = malloc(sizeof(PaggerRx));
    rx->out_queue = out_queue;
    rx->running = false;
    rx->external = false;

    rx->preset = malloc(sizeof(SubGhzRadioPreset));
    rx->preset->name = furi_string_alloc_set("AM650");
    rx->preset->frequency = 433920000;
    rx->preset->data = NULL;
    rx->preset->data_size = 0;
    rx->preset->latitude = 0;
    rx->preset->longitude = 0;

    rx->worker = subghz_worker_alloc();
    rx->environment = subghz_environment_alloc();
    subghz_environment_set_protocol_registry(rx->environment, (void*)&subghz_protocol_registry);
    rx->receiver = subghz_receiver_alloc_init(rx->environment);
    subghz_receiver_set_filter(rx->receiver, SubGhzProtocolFlag_Decodable);

    subghz_worker_set_overrun_callback(
        rx->worker, (SubGhzWorkerOverrunCallback)subghz_receiver_reset);
    subghz_worker_set_pair_callback(rx->worker, (SubGhzWorkerPairCallback)subghz_receiver_decode);
    subghz_worker_set_context(rx->worker, rx->receiver);

    subghz_devices_init();
    if(pagger_rx_ext_connected()) {
        furi_hal_power_enable_otg();
        rx->device = subghz_devices_get_by_name(SUBGHZ_DEVICE_CC1101_EXT_NAME);
        subghz_devices_begin(rx->device);
        rx->external = true;
    } else {
        rx->device = subghz_devices_get_by_name(SUBGHZ_DEVICE_CC1101_INT_NAME);
    }
    subghz_devices_reset(rx->device);
    subghz_devices_idle(rx->device);

    return rx;
}

void pagger_rx_free(PaggerRx* rx) {
    furi_assert(rx);
    pagger_rx_stop(rx);
    subghz_devices_sleep(rx->device);
    if(rx->external) {
        subghz_devices_end(rx->device);
        if(furi_hal_power_is_otg_enabled()) furi_hal_power_disable_otg();
    }
    subghz_devices_deinit();

    subghz_receiver_free(rx->receiver);
    subghz_environment_free(rx->environment);
    subghz_worker_free(rx->worker);
    furi_string_free(rx->preset->name);
    free(rx->preset);
    free(rx);
}

// Se ejecuta en el hilo del worker: serializa, extrae los campos y encola.
static void pagger_rx_decoded(
    SubGhzReceiver* receiver,
    SubGhzProtocolDecoderBase* decoder_base,
    void* context) {
    PaggerRx* rx = context;

    FlipperFormat* ff = flipper_format_string_alloc();
    if(subghz_protocol_decoder_base_serialize(decoder_base, ff, rx->preset) ==
       SubGhzProtocolStatusOk) {
        PaggerRawCapture cap = {0};
        FuriString* tmp = furi_string_alloc();
        uint32_t bit = 0;
        uint8_t key_data[8] = {0};

        flipper_format_rewind(ff);
        if(flipper_format_read_string(ff, "Protocol", tmp)) {
            strncpy(cap.protocol, furi_string_get_cstr(tmp), sizeof(cap.protocol) - 1);
        }
        flipper_format_rewind(ff);
        flipper_format_read_uint32(ff, "Bit", &bit, 1);
        cap.bits = bit;
        flipper_format_rewind(ff);
        if(flipper_format_read_hex(ff, "Key", key_data, sizeof(key_data))) {
            uint64_t key = 0;
            for(size_t i = 0; i < 8; i++) {
                key = (key << 8) | key_data[i];
            }
            cap.key = key;
            furi_message_queue_put(rx->out_queue, &cap, 0);
        }
        furi_string_free(tmp);
    }
    flipper_format_free(ff);

    subghz_receiver_reset(receiver);
}

bool pagger_rx_start(PaggerRx* rx, PaggerModelId model) {
    furi_assert(rx);
    if(rx->running) pagger_rx_stop(rx);

    uint32_t freq = pagger_models[model].frequency;
    if(!subghz_devices_is_frequency_valid(rx->device, freq)) {
        FURI_LOG_E(TAG, "Frecuencia invalida %lu", (unsigned long)freq);
        return false;
    }
    rx->preset->frequency = freq;

    subghz_receiver_reset(rx->receiver);
    subghz_receiver_set_rx_callback(rx->receiver, pagger_rx_decoded, rx);

    subghz_devices_reset(rx->device);
    subghz_devices_idle(rx->device);
    subghz_devices_load_preset(rx->device, FuriHalSubGhzPresetOok650Async, NULL);
    subghz_devices_set_frequency(rx->device, freq);
    subghz_devices_flush_rx(rx->device);
    subghz_devices_set_rx(rx->device);

    subghz_devices_start_async_rx(rx->device, subghz_worker_rx_callback, rx->worker);
    subghz_worker_start(rx->worker);
    rx->running = true;
    return true;
}

void pagger_rx_stop(PaggerRx* rx) {
    furi_assert(rx);
    if(!rx->running) return;
    if(subghz_worker_is_running(rx->worker)) {
        subghz_worker_stop(rx->worker);
        subghz_devices_stop_async_rx(rx->device);
    }
    subghz_devices_idle(rx->device);
    subghz_receiver_set_rx_callback(rx->receiver, NULL, NULL);
    rx->running = false;
}

bool pagger_rx_is_running(PaggerRx* rx) {
    return rx && rx->running;
}

bool pagger_rx_is_external(PaggerRx* rx) {
    return rx && rx->external;
}
