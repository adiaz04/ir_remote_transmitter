#include <Arduino.h>
#include <IRremoteESP8266.h>
#include "config.h"

#ifndef RECORD_MODE
#define RECORD_MODE 0
#endif

// =============================================================================
// RECORD MODE — flash with [env:record], open Serial Monitor, press buttons
// =============================================================================
#if RECORD_MODE

#include <IRrecv.h>
#include <IRutils.h>

IRrecv receiver(IR_RECV_PIN, 1024, 15, true);
decode_results results;

void setup() {
    Serial.begin(115200);
    receiver.enableIRIn();
    Serial.println("\n\nIR Recorder ready.");
    Serial.println("Point your remote at the receiver and press a button.\n");
}

void loop() {
    if (!receiver.decode(&results)) return;

    Serial.println("─────────────────────────────────────────────");

    if (results.decode_type != UNKNOWN) {
        Serial.printf("Protocol : %s\n", typeToString(results.decode_type, results.repeat).c_str());
        Serial.printf("Value    : 0x%llX\n", results.value);
        Serial.printf("Bits     : %d\n", results.bits);
        Serial.println("\n→ Paste into ir_codes.h (rename COMMAND_NAME):");
        Serial.printf("  {\"COMMAND_NAME\", %s, 0x%llXULL, %d, nullptr, 0},\n\n",
            typeToString(results.decode_type, false).c_str(),
            results.value,
            results.bits);
    } else {
        Serial.println("Protocol : UNKNOWN — printing raw timing");
        Serial.println("\n→ Paste into ir_codes.h (rename COMMAND_NAME in both lines):");
        Serial.print("  const uint16_t raw_COMMAND_NAME[] = {");
        for (uint16_t i = 1; i < results.rawlen; i++) {
            if (i > 1) Serial.print(", ");
            Serial.print(results.rawbuf[i] * kRawTick);
        }
        Serial.printf("};\n  {\"COMMAND_NAME\", UNKNOWN, 0, 0, raw_COMMAND_NAME, %u},\n\n",
            results.rawlen - 1);
    }

    receiver.resume();
}

// =============================================================================
// TRANSMIT MODE — flash with [env:transmit] after filling in ir_codes.h
// =============================================================================
#else

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <IRsend.h>
#include "ir_codes.h"
#include "ir_sequences.h"

IRsend    transmitter(IR_SEND_PIN);
WebServer server(80);

static void sendCommand(const IrCommand& cmd) {
    if (cmd.raw_data != nullptr) {
        transmitter.sendRaw(cmd.raw_data, cmd.raw_len, 38);
    } else {
        transmitter.send(cmd.protocol, cmd.value, cmd.bits);
    }
    Serial.printf("Sent: %s\n", cmd.name);
}

static const IrCommand* findCommand(const String& name) {
    for (size_t i = 0; i < IR_COMMAND_COUNT; i++) {
        if (name == IR_COMMANDS[i].name) return &IR_COMMANDS[i];
    }
    return nullptr;
}

static void handleRequest() {
    String uri = server.uri();

    // GET / or /status — return available commands and sequences as JSON
    if (uri == "/" || uri == "/status") {
        String json = "{\"device\":\"swamp_cooler\",\"ip\":\"";
        json += WiFi.localIP().toString();
        json += "\",\"commands\":[";
        for (size_t i = 0; i < IR_COMMAND_COUNT; i++) {
            if (i > 0) json += ",";
            json += "\"" + String(IR_COMMANDS[i].name) + "\"";
        }
        json += "],\"sequences\":[";
        for (size_t i = 0; i < IR_SEQUENCE_COUNT; i++) {
            if (i > 0) json += ",";
            json += "\"" + String(IR_SEQUENCES[i].name) + "\"";
        }
        json += "]}";
        server.send(200, "application/json", json);
        return;
    }

    // GET /ir/<command_name> — transmit a single IR signal
    if (uri.startsWith("/ir/")) {
        String name = uri.substring(4);
        const IrCommand* cmd = findCommand(name);
        if (cmd) {
            sendCommand(*cmd);
            server.send(200, "text/plain", "OK");
        } else {
            server.send(404, "text/plain", "Unknown command: " + name);
        }
        return;
    }

    // GET /sequence/<name> — transmit a sequence of IR signals with delays
    if (uri.startsWith("/sequence/")) {
        String name = uri.substring(10);
        for (size_t i = 0; i < IR_SEQUENCE_COUNT; i++) {
            if (name == IR_SEQUENCES[i].name) {
                const IrSequence& seq = IR_SEQUENCES[i];
                Serial.printf("Running sequence: %s\n", seq.name);
                for (uint8_t s = 0; s < seq.step_count; s++) {
                    const IrCommand* cmd = findCommand(seq.steps[s]);
                    if (cmd) {
                        sendCommand(*cmd);
                        if (s < seq.step_count - 1) delay(seq.delay_ms);
                    } else {
                        Serial.printf("  Skipping unknown step: %s\n", seq.steps[s]);
                    }
                }
                server.send(200, "text/plain", "OK");
                return;
            }
        }
        server.send(404, "text/plain", "Unknown sequence: " + name);
        return;
    }

    server.send(404, "text/plain", "Not found");
}

void setup() {
    Serial.begin(115200);
    transmitter.begin();

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (MDNS.begin("swamp-cooler")) {
        Serial.println("mDNS started: http://swamp-cooler.local");
    }

    server.onNotFound(handleRequest);
    server.begin();

    Serial.printf("IP: http://%s\n", WiFi.localIP().toString().c_str());
    Serial.println("\nAvailable endpoints:");
    Serial.println("  GET /status");
    for (size_t i = 0; i < IR_COMMAND_COUNT; i++) {
        Serial.printf("  GET /ir/%s\n", IR_COMMANDS[i].name);
    }
    for (size_t i = 0; i < IR_SEQUENCE_COUNT; i++) {
        Serial.printf("  GET /sequence/%s\n", IR_SEQUENCES[i].name);
    }
}

void loop() {
    server.handleClient();
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.reconnect();
    }
}

#endif
