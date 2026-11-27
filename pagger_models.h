#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/*
 * Codificacion de los buscapersonas Retekess, portada 1:1 de los generadores
 * web de Pagger (https://github.com/meoker/pagger).
 *
 * Todas las claves se manejan como valor de 24 bits, MSB primero, igual que
 * el "Hex key" de 6 caracteres de las webs de Pagger.
 */

typedef enum {
    PaggerModelT119, // Retekess T119 / TD165 (mismo algoritmo)
    PaggerModelTD157,
    PaggerModelTD174,
    PaggerModelCount,
} PaggerModelId;

typedef struct {
    uint32_t station;
    uint32_t pager;
    uint32_t action;
} PaggerFields;

typedef struct {
    const char* name; // nombre en menus
    const char* short_name; // cabecera de la vista de escucha
    const char* dir; // subcarpeta en /ext/subghz/pagger
    uint32_t frequency; // Hz
    const char* protocol; // nombre del protocolo Sub-GHz del Flipper
    uint8_t bits; // "Bit:" del fichero key
    uint32_t te_default; // "TE:" por defecto (valor de Pagger)
    uint32_t station_max;
    uint32_t pager_max;
    uint32_t call_action; // accion "llamar" usada al generar
    bool action_in_filename; // Pagger solo pone la accion en el nombre en T119/TD165
    const char* special_name; // "Turn-off" / "Desync"
    const char* special_suffix; // sufijo del fichero
    uint32_t special_pager;
    uint32_t special_action;
    uint8_t raw_timing_count; // nº de variantes de timing en el RAW
    uint16_t raw_timings[2][2]; // {corto, largo} en us
} PaggerModel;

extern const PaggerModel pagger_models[PaggerModelCount];

/** Campos -> clave de 24 bits (valor del campo Key del .sub). */
uint32_t pagger_encode(PaggerModelId id, uint32_t station, uint32_t pager, uint32_t action);

/** Clave capturada -> campos. */
PaggerFields pagger_decode(PaggerModelId id, uint64_t key);

/** 24 bits de datos (MSB primero) que se codifican en Manchester en el RAW. */
uint32_t pagger_raw_bits(PaggerModelId id, uint32_t key24);

/** Nombre legible de la accion (puede devolver NULL si es desconocida). */
const char* pagger_action_name(PaggerModelId id, uint32_t pager, uint32_t action);
