# IR Remote Transmitter

An ESP32 firmware that turns any IR remote into a Wi-Fi-controllable device. Built with PlatformIO and the IRremoteESP8266 library, it has two modes: **record** to capture IR codes from a physical remote, and **transmit** to replay those codes over HTTP.

## How it works

### Record mode

Flash with the `record` environment, point your remote at the IR receiver, and press buttons. The firmware decodes each signal and prints ready-to-paste lines for `ir_codes.h`.

```
Protocol : NEC
Value    : 0x30C738C7
Bits     : 32

→ Paste into ir_codes.h (rename COMMAND_NAME):
  {"COMMAND_NAME", NEC, 0x30C738C7ULL, 32, nullptr, 0},
```

For remotes using an unknown protocol, raw timing arrays are printed instead.

### Transmit mode

Flash with the `transmit` environment. The ESP32 connects to Wi-Fi, starts a web server, and is reachable at `http://swamp-cooler.local` (mDNS) or by IP.

| Endpoint | Description |
|---|---|
| `GET /status` | Returns available commands and sequences as JSON |
| `GET /ir/<name>` | Transmit a single IR command |
| `GET /sequence/<name>` | Transmit a named sequence of commands with delays |

## Setup

### Hardware

| Module | GPIO |
|---|---|
| IR receiver OUT | GPIO 4 (`IR_RECV_PIN`) |
| IR transmitter DATA | GPIO 14 (`IR_SEND_PIN`) |

### Configuration

Edit `include/config.h`:

```cpp
#define WIFI_SSID     "your_ssid"
#define WIFI_PASSWORD "your_password"

#define IR_RECV_PIN 4
#define IR_SEND_PIN 14
```

### Recording new commands

1. Flash: `pio run -e record -t upload`
2. Open serial monitor at 115200 baud
3. Press buttons on your remote — copy the printed lines into `include/ir_codes.h`

### Adding commands manually

Edit `include/ir_codes.h`:

```cpp
// Known protocol (e.g. NEC):
{"power_on", NEC, 0x20DF10EFULL, 32, nullptr, 0},

// Unknown protocol (raw timing):
const uint16_t raw_power_on[] = {9024, 4512, 564, 564, ...};
{"power_on", UNKNOWN, 0, 0, raw_power_on, sizeof(raw_power_on)/sizeof(raw_power_on[0])},
```

### Adding sequences

Edit `include/ir_sequences.h`:

```cpp
static const char* my_steps[] = {"power_toggle", "cool_toggle"};

// Add to IR_SEQUENCES:
{"my_sequence", my_steps, 2, 1000},  // 1000ms between steps
```

### Flashing transmit firmware

```
pio run -e transmit -t upload
```

## Dependencies

- [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266) `^2.8.6`
- PlatformIO with `espressif32` platform
