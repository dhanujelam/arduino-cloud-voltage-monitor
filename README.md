# Arduino IoT Cloud Voltage & Health Monitor

![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![Cloud](https://img.shields.io/badge/Cloud-Arduino%20IoT%20Cloud-00979D)
![Display](https://img.shields.io/badge/Display-SSD1306%20128x32%20OLED-purple)
![License](https://img.shields.io/badge/License-MIT-lightgrey)

Recovered ESP32 voltage telemetry and system-health monitor (showcased at CIT's **First-Year Innovative Ideas Competition** as **"Smart Vehicle Health System"**) integrated with **Arduino IoT Cloud**, featuring a `128×32` SSD1306 OLED readout, configurable `BeepPattern` alarm state machine, local web server, and remote buzzer toggle.

---

## Arduino IoT Cloud Variable Schema (`thingProperties.h`)

| Variable | Type | Permission | Policy | Purpose |
|---|---|---|---|---|
| `voltage` | `float` | `READ` | `ON_CHANGE` | Monitored DC supply voltage |
| `systemState` | `String` | `READ` | `ON_CHANGE` | Current FSM health state |
| `isAlarmActive` | `bool` | `READ` | `ON_CHANGE` | Active fault flag |
| `ledRedStatus` | `bool` | `READ` | `ON_CHANGE` | Fault LED indicator state |
| `ledGreenStatus` | `bool` | `READ` | `ON_CHANGE` | Normal LED indicator state |
| `buzzerEnable` | `bool` | `READWRITE` | `ON_CHANGE` | Remote alarm mute/unmute (`onBuzzerEnableChange`) |

## Dashboard Setup (Recovered Cloud Layout)
- **Voltage** time-series chart (`15D` / `7D` / `1D` / `1H` / `LIVE`)
- **Voltage** gauge (`0.0 – 12.0 V`)

## Setup & Secrets
1. Replace placeholders in `firmware/cloud_voltage_monitor/thingProperties.h`:
   - `YOUR_ARDUINO_CLOUD_DEVICE_ID`
   - `YOUR_ARDUINO_CLOUD_SECRET_KEY`
   - `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`
2. Required libraries: `ArduinoIoTCloud`, `Arduino_ConnectionHandler`, `Adafruit GFX`, `Adafruit SSD1306`.

> **Security Note:** Original Arduino IoT Cloud device keys and Wi-Fi credentials were scrubbed before publishing.

## License
MIT License — see [LICENSE](LICENSE).
