#pragma once

#include <IRremoteESP8266.h>

struct IrCommand {
    const char*     name;      // used in HTTP path: /ir/<name>
    decode_type_t   protocol;
    uint64_t        value;
    uint16_t        bits;
    const uint16_t* raw_data;  // non-null only for unknown protocols
    uint16_t        raw_len;
};

// ── Raw buffers (only needed for UNKNOWN protocol commands) ───────────────────
// The recorder will print these if your remote uses an unrecognised protocol.
// Example:
//   const uint16_t raw_power_on[] = {9024, 4512, 564, 564, ...};

// ── Command table ─────────────────────────────────────────────────────────────
// Run the [record] build, press each button on your remote, then paste the
// printed lines here. Rename COMMAND_NAME to something meaningful.
//
// Known-protocol example (NEC):
//   {"power_on",  NEC,  0x20DF10EFULL, 32, nullptr, 0},
//
// Unknown-protocol example (raw):
//   {"power_on",  UNKNOWN, 0, 0, raw_power_on, sizeof(raw_power_on)/sizeof(raw_power_on[0])},

const IrCommand IR_COMMANDS[] = {
    {"power_toggle", NEC, 0x30C738C7ULL, 32, nullptr, 0},
    {"cool_toggle", NEC, 0x30C78877ULL, 32, nullptr, 0},
    {"swing_toggle", NEC, 0x30C7B847ULL, 32, nullptr, 0},
    {"fan_speed_plus", NEC, 0x30C79867ULL, 32, nullptr, 0},
    {"fan_speed_minus", NEC, 0x30C718E7ULL, 32, nullptr, 0},
};

const size_t IR_COMMAND_COUNT = sizeof(IR_COMMANDS) / sizeof(IR_COMMANDS[0]);
