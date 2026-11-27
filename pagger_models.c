#include "pagger_models.h"

const PaggerModel pagger_models[PaggerModelCount] = {
    [PaggerModelT119] =
        {
            .name = "Retekess T119 / TD165",
            .short_name = "T119/165",
            .dir = "T119_TD165",
            .frequency = 433920000,
            .protocol = "Princeton",
            .bits = 24,
            .te_default = 271,
            .station_max = 8191,
            .pager_max = 999,
            .call_action = 0,
            .action_in_filename = true,
            .special_name = "Turn-off",
            .special_suffix = "turnoff",
            .special_pager = 1005,
            .special_action = 0,
            .raw_timing_count = 2,
            .raw_timings = {{200, 600}, {300, 800}},
        },
    [PaggerModelTD157] =
        {
            .name = "Retekess TD157",
            .short_name = "TD157",
            .dir = "TD157",
            .frequency = 433920000,
            .protocol = "Princeton",
            .bits = 24,
            .te_default = 212,
            .station_max = 1023,
            .pager_max = 999,
            .call_action = 2, // '0010'
            .action_in_filename = false,
            .special_name = "Turn-off",
            .special_suffix = "turnoff",
            .special_pager = 999,
            .special_action = 15, // '1111'
            .raw_timing_count = 1,
            .raw_timings = {{200, 600}, {0, 0}},
        },
    [PaggerModelTD174] =
        {
            .name = "Retekess TD174",
            .short_name = "TD174",
            .dir = "TD174",
            .frequency = 433889000,
            .protocol = "SMC5326",
            .bits = 25,
            .te_default = 326,
            .station_max = 8191,
            .pager_max = 10,
            .call_action = 0,
            .action_in_filename = false,
            .special_name = "Desync",
            .special_suffix = "desync",
            .special_pager = 237,
            .special_action = 3,
            .raw_timing_count = 1,
            .raw_timings = {{300, 900}, {0, 0}},
        },
};

// Invierte los 'len' bits menos significativos de 'value'.
static uint32_t reverse_bits(uint32_t value, uint8_t len) {
    uint32_t res = 0;
    for(uint8_t i = 0; i < len; i++) {
        res = (res << 1) | (value & 1);
        value >>= 1;
    }
    return res;
}

uint32_t pagger_encode(PaggerModelId id, uint32_t station, uint32_t pager, uint32_t action) {
    switch(id) {
    case PaggerModelT119: {
        // [station 13 inv][pager 10 inv][action 1 inv]
        uint32_t s = reverse_bits(station & 0x1FFF, 13);
        uint32_t p = reverse_bits(pager & 0x3FF, 10);
        uint32_t a = reverse_bits(action & 0x1, 1);
        return (s << 11) | (p << 1) | a;
    }
    case PaggerModelTD157: {
        // [station 10][pager 10][action 4] (sin invertir)
        uint32_t s = station & 0x3FF;
        uint32_t p = pager & 0x3FF;
        uint32_t a = action & 0xF;
        return (s << 14) | (p << 4) | a;
    }
    case PaggerModelTD174: {
        // [station 13 inv][action 2 inv][pager 8 inv][0]
        uint32_t s = reverse_bits(station & 0x1FFF, 13);
        uint32_t a = reverse_bits(action & 0x3, 2);
        uint32_t p = reverse_bits(pager & 0xFF, 8);
        return (s << 11) | (a << 9) | (p << 1);
    }
    default:
        return 0;
    }
}

PaggerFields pagger_decode(PaggerModelId id, uint64_t key) {
    PaggerFields f = {0};
    uint32_t v = (uint32_t)(key & 0xFFFFFF);
    switch(id) {
    case PaggerModelT119:
        f.station = reverse_bits((v >> 11) & 0x1FFF, 13);
        f.pager = reverse_bits((v >> 1) & 0x3FF, 10);
        f.action = reverse_bits(v & 0x1, 1);
        break;
    case PaggerModelTD157:
        f.station = (v >> 14) & 0x3FF;
        f.pager = (v >> 4) & 0x3FF;
        f.action = v & 0xF;
        break;
    case PaggerModelTD174:
        f.station = reverse_bits((v >> 11) & 0x1FFF, 13);
        f.action = reverse_bits((v >> 9) & 0x3, 2);
        f.pager = reverse_bits((v >> 1) & 0xFF, 8);
        break;
    default:
        break;
    }
    return f;
}

uint32_t pagger_raw_bits(PaggerModelId id, uint32_t key24) {
    // Para T119/TD157 los bits RAW coinciden con la clave de 24 bits.
    // Para TD174, Pagger antepone '01' a una trama de 24 bits (el bit menos
    // significativo de la clave es un relleno 0 que no se transmite aqui).
    if(id == PaggerModelTD174) {
        return (0x1 << 23) | (key24 >> 1);
    }
    return key24;
}

const char* pagger_action_name(PaggerModelId id, uint32_t pager, uint32_t action) {
    const PaggerModel* m = &pagger_models[id];
    if(pager == m->special_pager && action == m->special_action) {
        return m->special_name;
    }
    switch(id) {
    case PaggerModelT119:
        return action == 0 ? "Ring" : "Mute";
    case PaggerModelTD157:
        return action == 2 ? "Ring" : NULL;
    case PaggerModelTD174:
        return action == 0 ? "Ring" : NULL;
    default:
        return NULL;
    }
    return NULL;
}
