#pragma once

#include <furi.h>
#include "pagger_models.h"

/* Una captura en crudo tal cual sale del decodificador Sub-GHz. */
typedef struct {
    char protocol[20];
    uint32_t bits;
    uint64_t key;
} PaggerRawCapture;

typedef struct PaggerRx PaggerRx;

/* El worker empuja cada captura decodificada a esta cola (no bloquea la GUI). */
PaggerRx* pagger_rx_alloc(FuriMessageQueue* out_queue);

void pagger_rx_free(PaggerRx* rx);

/* Arranca la escucha en la frecuencia del modelo indicado. */
bool pagger_rx_start(PaggerRx* rx, PaggerModelId model);

void pagger_rx_stop(PaggerRx* rx);

bool pagger_rx_is_running(PaggerRx* rx);

/* true si se esta usando un modulo CC1101 externo. */
bool pagger_rx_is_external(PaggerRx* rx);
