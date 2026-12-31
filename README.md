![Dashboard](Screenshot 2026-12-30 233857.png)

# Buoy Monitoring Station (SCADA Prototype)

A small coastal buoy monitoring station built with an ESP32, MQTT and Ignition. It reads sensors, shows and records them on a web dashboard, raises alarms, and controls a bilge pump automatically or by operator command.

The pump is **simulated by a relay**. No real pump is connected.

## Architecture

```mermaid
flowchart LR
    S[Sensors] --> E[ESP32]
    E --> R[Relay: bilge pump]
    E <-- MQTT over Wi-Fi --> B[MQTT Distributor]
    B <--> M[MQTT Engine]
    M <--> I[Ignition tags]
    I --> H[Historian]
    I <--> D[Perspective dashboard]
```

## Features

- Air temperature, humidity and leak level readings
- Live dashboard and trend chart
- Historical logging every 5 seconds
- Alarms: high humidity, water ingress and station offline
- Auto and Manual pump control from the dashboard
- Automatic fallback to Auto if the connection is lost
- Offline detection using an MQTT last will

## Hardware

| Part | Purpose |
|---|---|
| ESP32 (WROOM-32) | Field controller |
| AHT21 (on an ENS160+AHT21 board) | Air temperature and humidity |
| Capacitive soil moisture sensor | Stand-in for a leak detector |
| 5 V relay module | Simulated bilge pump |
| 2N3904 transistor and 10 kΩ resistor | Drives the relay from a 3.3 V pin |

### Wiring

| Signal | ESP32 pin |
|---|---|
| Moisture sensor output | GPIO34 |
| AHT21 SDA | GPIO21 |
| AHT21 SCL | GPIO22 |
| Transistor base (through 1 kΩ) | GPIO26 |

The transistor's collector connects to the relay's IN pin and its emitter to ground. The 10 kΩ resistor pulls GPIO26 to ground. The relay is powered from VIN (5 V), and the sensors from 3V3.

## Control logic

- **Auto:** the pump starts when the leak level is above 50% and stops below 10%. The gap prevents rapid switching.
- **Manual:** the operator switches the pump from the dashboard.
- **Failsafe:** if Wi-Fi or the broker connection is lost, the controller returns to Auto. The logic runs on the ESP32, so it does not depend on the dashboard.

## MQTT topics

| Topic | Direction | Values |
|---|---|---|
| `station1/temperature` | ESP32 to Ignition | °C |
| `station1/humidity` | ESP32 to Ignition | % |
| `station1/moisture` | ESP32 to Ignition | 0 to 100 % |
| `station1/pump` | ESP32 to Ignition | 0 or 1 |
| `station1/mode` | ESP32 to Ignition | AUTO or MANUAL |
| `station1/status` | ESP32 / broker | 1 online, 0 offline |
| `station1/cmd/mode` | Ignition to ESP32 | AUTO or MANUAL |
| `station1/cmd/pump` | Ignition to ESP32 | 0 or 1 |

## Setup

1. Install Arduino IDE with the Espressif ESP32 board package, plus the PubSubClient and Adafruit AHTX0 libraries.
2. Create `secrets.h` next to the sketch with `WIFI_NAME`, `WIFI_PASS` and `MQTT_PASS`.
3. Set `BROKER_IP` in the sketch to the Ignition computer's address.
4. In Ignition Maker Edition, install Cirrus Link MQTT Distributor and MQTT Engine.
5. Add an MQTT user for the ESP32, and a custom namespace subscribed to `station1/#`.
6. Import the Ignition project. Tags, alarms and the historian are gateway or tag settings, so they may need to be recreated.

## Problems solved

| Problem | Cause and fix |
|---|---|
| Boot loop with checksum errors | Lowered flash frequency to 40 MHz |
| Relay would not switch off | 3.3 V signal did not suit the 5 V module; added a transistor driver |
| ESP32 could not reach the broker | Windows network was set to Public; changed to Private and allowed port 1883 |
| ESP32 could not find Wi-Fi | Network name in the code did not match the name broadcast |
| Dashboard showed old values while offline | Added a last will and an offline alarm |

## Limitations

- While the station is offline, the dashboard still shows the last values received.
- Readings taken during an outage are not stored or replayed.
- The moisture percentage is relative to a simple dry and wet calibration.

## Next steps

- High-water override above 80%, even in Manual
- Maintenance mode that keeps the pump off, with an alarm and time limit
- Voltage and current monitoring (INA226)
- Tilt and vibration sensing (MPU6050)
- Offline buffering with MQTT Sparkplug B
- Anomaly detection and an asset health score
