![Logo-Omicron-Vector](https://github.com/Omicron-IoT-Solutions/Kontrolog/assets/141452095/1d867a2d-2f0b-40eb-bbb9-566f306320ba)

# Kontrolog BSP: librería Full-Code para el Kontrolog Mini y el Kontrolog MAX

![Kontrolog](https://github.com/user-attachments/assets/3c36e7a4-af7c-48ac-956f-898242bd6b71)

📄 [English version](./README.md)

Programe su **Kontrolog Mini** o **Kontrolog MAX** (dataloggers / PLC con ESP32 de Omicron IoT
Solutions) con su propio código, en el **Arduino IDE** o en **PlatformIO**. Una sola librería para
las dos tarjetas: entradas analógicas y digitales, relés, LEDs, buzzer, RS-485 (Modbus RTU), WiFi y
el módulo de comunicación Sigfox / LoRaWAN, con 12 ejemplos listos para usar.

> Este es el modo **Full-Code**: su programa reemplaza el firmware del Kontrolog. Para usar el
> Kontrolog con su firmware estándar (configuración desde el display, el portal o la nube), vea la
> rama **No-Code**.

---

## 1. Instalación

### Arduino IDE

1. Instale las tarjetas ESP32: *Archivo > Preferencias > Gestor de URLs adicionales de tarjetas*:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`, luego
   *Herramientas > Placa > Gestor de tarjetas*, busque **esp32** (de Espressif Systems) e instale la
   versión **2.0.17** (la librería está probada con las versiones 2.0.x; la 3.x aún no está
   probada).
2. Descargue esta librería: en GitHub, rama **Full-Code**, *Code > Download ZIP*.
3. *Programa > Incluir librería > Añadir biblioteca .ZIP...* y elija el archivo descargado.
4. Seleccione la placa **ESP32 Dev Module** (*Herramientas > Placa > esp32*) y el puerto COM de su
   Kontrolog.
5. Los ejemplos están en *Archivo > Ejemplos > Kontrolog*. El ejemplo 09 necesita además la
   librería **PubSubClient** (*Herramientas > Administrar bibliotecas*, busque PubSubClient de
   Nick O'Leary).

### PlatformIO (Visual Studio Code)

Cree un proyecto para la placa **Espressif ESP32 Dev Module** con el framework **Arduino**, y
escriba en `platformio.ini`:

```ini
[env:kontrolog]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    https://github.com/Omicron-IoT-Solutions/Kontrolog.git#Full-Code
```

PlatformIO descarga la librería (y PubSubClient) en la primera compilación. Para probar un ejemplo,
copie el archivo `.ino` de `examples/<ejemplo>/` en `src/main.cpp` y agregue
`#include <Arduino.h>` al comienzo.

### Conexión del Kontrolog

Conecte el Kontrolog al PC por su puerto de programación (vea el manual de usuario en
[`extras/`](./extras)). Si Windows no muestra un puerto COM nuevo, instale el driver del conversor
USB-serial (CH340). Los ejemplos escriben en el monitor serie a **115200** baudios.

---

## 2. Uso

Incluya el archivo de su tarjeta; este selecciona los pines y los chips de esa tarjeta. Llame
primero `board_init()` en `setup()`:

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

Los ejemplos incluyen `<KontrologMini.h>`: para un **Kontrolog MAX** cambie esa línea por
`<KontrologMax.h>`. No hay que cambiar nada más.

Las entradas y salidas se numeran como están marcadas en la tarjeta: IN1..INn, OUT1..OUTn.

| | Kontrolog Mini | Kontrolog MAX |
|---|---|---|
| Entradas analógicas (`board_analog_read(n)`) | IN1, IN2 | IN1..IN5 |
| Entradas digitales (`board_input_read(n)`) | IN3..IN5 | IN6..IN8 |
| Voltaje de alimentación | `BOARD_AIN_VDC` | `BOARD_AIN_VDC` |
| Corriente AC | | `BOARD_AIN_IAC` |
| Salidas (`board_output_set(n, on)`) | OUT1, OUT2 relés, OUT3 digital | OUT1..OUT5 relés |
| LEDs | RGB + LED 2 | RGB + un LED por relé |
| RS-485 (Modbus RTU) | sí | sí |
| Módulo de comunicación | Sigfox / LoRaWAN (LSM110A) | Sigfox / LoRaWAN (LSM110A) |

Funciones (los archivos de `src/kontrolog/` explican cada una):

| Archivo | |
|---|---|
| `kontrolog/board.h` | la tarjeta: entradas, salidas, LEDs, buzzer, dirección del RS-485, reset del módulo |
| `kontrolog/sensors.h` | NTC 10k, 4-20 mA, 0-10 V, contacto seco, voltaje de alimentación |
| `kontrolog/modbus_rtu.h` | maestro Modbus RTU en el puerto RS-485 (funciones 03, 04, 06, 16) |
| `kontrolog/command.h` | comandos del Kontrolog: trama de bajada de 8 bytes (`GG SS PP VVVVVVVV NN`), comandos de texto (`12_1=1`), trama de respuesta |
| `kontrolog/com_module.h` | comandos AT del módulo de comunicación (LSM110A: Sigfox o LoRaWAN) |

---

## 3. Ejemplos

| Ejemplo | |
|---|---|
| 01_LEDs_Buzzer | colores del LED RGB y buzzer |
| 02_Analog_Inputs | NTC, 4-20 mA, 0-10 V, contacto seco y voltaje de alimentación |
| 03_Digital_Inputs | entradas digitales y conteo de pulsos |
| 04_Relays | salidas una tras otra |
| 05_Thermostat | termostato de refrigeración: NTC en IN1, relé OUT1 |
| 06_Modbus_RTU | leer los registros de un equipo Modbus RTU (RS-485) |
| 07_Commands | comandos del Kontrolog y tramas de bajada desde el monitor serie |
| 08_WiFi_Ubidots_HTTP | publicar en Ubidots con el API HTTP (HTTPS) y manejar OUT1 desde un dashboard |
| 09_WiFi_MQTT | publicar con MQTT (Ubidots o cualquier broker) y manejar OUT1 con una suscripción |
| 10_WiFi_NodeRED | enviar a su propio servidor Node-RED (`flow.json` para importar) y manejar OUT1 desde él |
| 11_Sigfox | enviar las lecturas por Sigfox; los comandos de bajada manejan las salidas |
| 12_LoRaWAN | enviar las lecturas por LoRaWAN (OTAA, p. ej. The Things Network); los comandos de bajada manejan las salidas |

- **Ejemplos WiFi (08-10)**: escriba su red, servidor y token en las constantes del comienzo.
  Nunca comparta ni publique un programa con sus contraseñas o su token.
- **Sigfox (11)**: necesita la antena y el equipo registrado en el backend de Sigfox con el ID y el
  PAC que el ejemplo muestra al arrancar. Sigfox permite 140 mensajes de subida y 4 de bajada al
  día.
- **LoRaWAN (12)**: necesita la antena y un gateway LoRaWAN con cobertura. Registre el equipo en
  su servidor de red (p. ej. TTN) con el DevEUI que el ejemplo muestra al arrancar, deje que el
  servidor genere el AppKey y escríbalo en el programa.

> ⚠️ **Claves LoRaWAN**: el módulo LSM110A viene con claves de ejemplo públicas (JoinEUI
> `0101010101010101` y un AppKey de ejemplo publicado por el fabricante del chip). Úselas solo
> para probar el ejemplo en el banco; en una instalación use siempre su propio AppKey.

---

## 4. Documentación

[`extras/`](./extras) tiene las hojas de datos, los manuales de usuario y los esquemáticos de las
dos tarjetas (inglés y español), y las hojas de datos y manuales de comandos AT de los componentes
(módulo LSM110A, ADC TLA2528 y TLA2518).

Tutoriales en video en [nuestro canal de YouTube](https://www.youtube.com/@Omicron-IoT-Solutions):
[Descubre el Kontrolog Mini](https://www.youtube.com/playlist?list=PLyuRcsMDP86IOURtYkReIhPS_bhISVsvN),
[Descubre el Kontrolog MAX](https://www.youtube.com/playlist?list=PLyuRcsMDP86IHX1T18kCR3aChnrA_CRiJ).

## 5. Soporte

- 📧 Correo: [solutions@omicroniot.com](mailto:solutions@omicroniot.com)
- 📱 WhatsApp / Teléfono: [+57 317 4365062](https://api.whatsapp.com/send?phone=573174365062)

Licencia: MIT (vea [LICENSE](./LICENSE)).
