#pragma once

struct IrSequence {
    const char*  name;
    const char** steps;        // command names from IR_COMMANDS
    uint8_t      step_count;
    uint16_t     delay_ms;     // pause between each IR signal
};

// ── Sequence step lists ───────────────────────────────────────────────────────
static const char* startup_steps[]  = {"power_toggle", "cool_toggle", "swing_toggle"};
static const char* shutdown_steps[] = {"power_toggle"};

// ── Sequence table ────────────────────────────────────────────────────────────
const IrSequence IR_SEQUENCES[] = {
    //  name         steps            count  delay(ms)
    {"startup",  startup_steps,  3,   1000},

    {"shutdown", shutdown_steps, 1,   0},
};

const size_t IR_SEQUENCE_COUNT = sizeof(IR_SEQUENCES) / sizeof(IR_SEQUENCES[0]);
