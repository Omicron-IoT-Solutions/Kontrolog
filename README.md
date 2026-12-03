![Logo-Omicron-Vector](https://github.com/Omicron-IoT-Solutions/Kontrolog/assets/141452095/1d867a2d-2f0b-40eb-bbb9-566f306320ba)

# Kontrolog BSP: Full-Code library for the Kontrolog Mini and Kontrolog MAX

![Kontrolog](https://github.com/user-attachments/assets/3c36e7a4-af7c-48ac-956f-898242bd6b71)

📄 [Versión en español](./README.es.md)

Program your **Kontrolog Mini** or **Kontrolog MAX** (ESP32 dataloggers / PLC by Omicron IoT
Solutions) with your own code, in the **Arduino IDE** or in **PlatformIO**. One library for both
boards: analog and digital inputs, relays, LEDs, buzzer, RS-485 (Modbus RTU), WiFi and the
Sigfox / LoRaWAN communication module, with 12 ready-to-use examples.

> This is the **Full-Code** mode: your program replaces the Kontrolog firmware. To use the
> Kontrolog with its standard firmware (configuration from the display, the portal or the cloud),
> see the **No-Code** branch.

---

## 1. Install

### Arduino IDE

1. Install the ESP32 boards: *File > Preferences > Additional boards manager URLs*:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`, then
   *Tools > Board > Boards Manager*, search **esp32** (by Espressif Systems) and install version
   **2.0.17** (the library is tested with the 2.0.x versions; 3.x is not tested yet).
2. Download this library: on GitHub, branch **Full-Code**, *Code > Download ZIP*.
3. *Sketch > Include Library > Add .ZIP Library...* and choose the downloaded file.
4. Select the board **ESP32 Dev Module** (*Tools > Board > esp32*) and the COM port of your
   Kontrolog.
5. The examples are in *File > Examples > Kontrolog*. Example 09 also needs the **PubSubClient**
   library (*Tools > Manage Libraries*, search PubSubClient by Nick O'Leary).

### PlatformIO (Visual Studio Code)

Create a project for the board **Espressif ESP32 Dev Module** with the framework **Arduino**, and
write in `platformio.ini`:

```ini
[env:kontrolog]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    https://github.com/Omicron-IoT-Solutions/Kontrolog.git#Full-Code
```

PlatformIO downloads the library (and PubSubClient) on the first build. To try an example, copy the
`.ino` file of `examples/<example>/` into `src/main.cpp` and add `#include <Arduino.h>` at the top.

### Connect the Kontrolog

Connect the Kontrolog to the PC through its programming port (see the user's manual in
[`extras/`](./extras)). If Windows does not show a new COM port, install the driver of the USB-serial
converter (CH340). The examples print on the serial monitor at **115200** baud.

---

## 2. Use

Include the header of your board; it selects the pins and chips of that board. Call
`board_init()` first in `setup()`:

```cpp
#include <KontrologMini.h>      // Kontrolog MAX: #include <KontrologMax.h>

void setup() {
  Serial.begin(115200);
  board_init();                 // always first: pins, relays off, ADC
}

void loop() {
  float t = kl_ntc10k_celsius(board_analog_average(1));   // NTC on IN1
  board_output_set(1, t > 5.0);                            // relay OUT1
  Serial.printf("IN1 %.1f C\n", t);
  delay(1000);
}
```

The examples include `<KontrologMini.h>`: for a **Kontrolog MAX** change that line to
`<KontrologMax.h>`. Nothing else changes.

Inputs and outputs are numbered as printed on the board: IN1..INn, OUT1..OUTn.

| | Kontrolog Mini | Kontrolog MAX |
|---|---|---|
| Analog inputs (`board_analog_read(n)`) | IN1, IN2 | IN1..IN5 |
| Digital inputs (`board_input_read(n)`) | IN3..IN5 | IN6..IN8 |
| Supply voltage | `BOARD_AIN_VDC` | `BOARD_AIN_VDC` |
| AC current | | `BOARD_AIN_IAC` |
| Outputs (`board_output_set(n, on)`) | OUT1, OUT2 relays, OUT3 digital | OUT1..OUT5 relays |
| LEDs | RGB + LED 2 | RGB + one LED per relay |
| RS-485 (Modbus RTU) | yes | yes |
| Communication module | Sigfox / LoRaWAN (LSM110A) | Sigfox / LoRaWAN (LSM110A) |

Functions (the headers in `src/kontrolog/` explain each one):

| Header | |
|---|---|
| `kontrolog/board.h` | the board: inputs, outputs, LEDs, buzzer, RS-485 direction, module reset |
| `kontrolog/sensors.h` | NTC 10k, 4-20 mA, 0-10 V, dry contact, supply voltage |
| `kontrolog/modbus_rtu.h` | Modbus RTU master on the RS-485 port (functions 03, 04, 06, 16) |
| `kontrolog/command.h` | Kontrolog commands: 8-byte downlink frame (`GG SS PP VVVVVVVV NN`), text commands (`12_1=1`), answer frame |
| `kontrolog/com_module.h` | AT commands of the communication module (LSM110A: Sigfox or LoRaWAN) |

---

## 3. Examples

| Example | |
|---|---|
| 01_LEDs_Buzzer | RGB LED colors and buzzer |
| 02_Analog_Inputs | NTC, 4-20 mA, 0-10 V, dry contact and supply voltage |
| 03_Digital_Inputs | digital inputs and pulse counting |
| 04_Relays | outputs one after the other |
| 05_Thermostat | cooling thermostat: NTC on IN1, relay OUT1 |
| 06_Modbus_RTU | read the registers of a Modbus RTU device (RS-485) |
| 07_Commands | Kontrolog commands and downlink frames from the serial monitor |
| 08_WiFi_Ubidots_HTTP | publish to Ubidots with the HTTP API (HTTPS) and switch OUT1 from a dashboard |
| 09_WiFi_MQTT | publish with MQTT (Ubidots or any broker) and switch OUT1 with a subscription |
| 10_WiFi_NodeRED | post to your own Node-RED server (`flow.json` to import) and switch OUT1 from it |
| 11_Sigfox | send the readings by Sigfox; commands by downlink switch the outputs |
| 12_LoRaWAN | send the readings by LoRaWAN (OTAA, e.g. The Things Network); commands by downlink switch the outputs |

- **WiFi examples (08-10)**: write your network, server and token in the constants at the top.
  Never share or publish a sketch with your passwords or token in it.
- **Sigfox (11)**: needs the antenna and the device registered in the Sigfox backend with the ID
  and PAC that the example prints at start. Sigfox allows 140 uplinks and 4 downlinks a day.
- **LoRaWAN (12)**: needs the antenna and a LoRaWAN gateway in range. Register the device in your
  network server (e.g. TTN) with the DevEUI that the example prints at start, let the server
  generate the AppKey and write it in the sketch.

> ⚠️ **LoRaWAN keys**: the LSM110A module comes with public sample keys (JoinEUI
> `0101010101010101` and a sample AppKey published by the chip maker). Use them only to try the
> example on a bench; for an installation always use your own AppKey.

---

## 4. Documentation

[`extras/`](./extras) has the datasheets, user's manuals and schematics of both boards (English and
Spanish), and the datasheets and AT command manuals of the components (LSM110A module, TLA2528
and TLA2518 ADCs).

Video tutorials on [our YouTube channel](https://www.youtube.com/@Omicron-IoT-Solutions):
[Discover the Kontrolog Mini](https://www.youtube.com/playlist?list=PLyuRcsMDP86IX-V9vOogLy5s5wDVxQtYA),
[Discover the Kontrolog MAX](https://www.youtube.com/playlist?list=PLyuRcsMDP86JDWZMzDZXQ3Q6dz31OY2ym).

## 5. Support

- 📧 Email: [solutions@omicroniot.com](mailto:solutions@omicroniot.com)
- 📱 WhatsApp / Phone: [+57 317 4365062](https://api.whatsapp.com/send?phone=573174365062)

License: MIT (see [LICENSE](./LICENSE)).
