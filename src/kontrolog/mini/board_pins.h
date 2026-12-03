// Kontrolog Mini hardware: pins and chip channels.
// Only the board layer (src/boards/mini) and the start of the serial ports use these numbers:
// the rest of the firmware uses the functions of include/board.h.
#ifndef board_pins_h
#define board_pins_h

#define BOARD_NAME              "Kontrolog Mini"
#define BOARD_KONTROLOG_MINI    1

// ---- Inputs and outputs (numbers of the protocol map)
#define BOARD_AIN_IN1           1       // board_analog_read() channels
#define BOARD_AIN_IN2           2
#define BOARD_AIN_INPUTS        2       // IN1..IN2 are analog (BOARD_AIN_INn = n)
#define BOARD_AIN_VDC           9       // Supply voltage
#define BOARD_VDC_DIODE_DROP    14      // 1.4 V added to VDC on external supply (diode bridge)
#define BOARD_DIN_FIRST         3       // Digital inputs IN3..IN5
#define BOARD_DIN_LAST          5
#define BOARD_DIN_DISPLAY_MASK  (1 << 4)    // IN5 is the external display port (DIGITAL_INPUT_MASK)
#define BOARD_DS18B20_A_INPUT   3       // Inputs that accept a DS18B20 sensor, and their pins
#define BOARD_DS18B20_A_PIN     33
#define BOARD_DS18B20_B_INPUT   4
#define BOARD_DS18B20_B_PIN     25
#define BOARD_INPUTS            5       // IN1..IN5 (Ko.IN[1..5])
#define BOARD_ALARM_INPUTS      2       // Inputs with high / low alarms: IN1, IN2 (alarm code = input number)
#define BOARD_ALARM_CODE_VDC    6       // Alarm code of the DC voltage (uplink byte 11)
#define BOARD_OUTPUTS           3       // OUT1, OUT2 relays (TLA2528), OUT3 digital output (GPIO)
#define BOARD_FRAME_LEN         18      // Uplink frame (LoRaWAN, WiFi); Sigfox sends bytes 0..11
#define BOARD_OUT_DISPLAY_MASK  (1 << 2)    // OUT3 is the external display port (OUTPUT_MASK)
#define BOARD_LED_OUT1          BOARD_LED_RED   // Panel LEDs that show the relay state (display.cpp)
#define BOARD_LED_OUT2          BOARD_LED_AUX

// ---- ESP32 GPIO
#define BOARD_PIN_LED_RED       32      // RGB LED, active low
#define BOARD_PIN_LED_GREEN     15
#define BOARD_PIN_LED_BLUE      13
#define BOARD_PIN_LED_AUX       2       // LED 2: relay 2 status, active low
#define BOARD_PIN_BUZZER        17

#define BOARD_PIN_COM_EN        26      // Communication module (Sigfox / LoRa) enable
#define BOARD_PIN_COM_RX        35      // Serial1
#define BOARD_PIN_COM_TX        27

#define BOARD_PIN_IN3           33
#define BOARD_PIN_IN4           25
#define BOARD_PIN_IN5           16      // Shared with the external display TX
#define BOARD_PIN_OUT3          4       // Shared with the external display RX

#define BOARD_PIN_RS485_EN      18      // RS-485 direction (high = transmit)
#define BOARD_PIN_RS485_TX      21      // Serial2
#define BOARD_PIN_RS485_RX      19

#define BOARD_PIN_I2C_SDA       23      // TLA2528 ADC / IO expander
#define BOARD_PIN_I2C_SCL       22

#define BOARD_PIN_DISPLAY_RX    4       // External display port (Serial), see BOARD_PIN_OUT3 / IN5
#define BOARD_PIN_DISPLAY_TX    16

// ---- TLA2528 channels
#define TLA_CH_REL1             3       // Relay 1 (OUT1)
#define TLA_CH_REL2             2       // Relay 2 (OUT2)
#define TLA_CH_IN1              5       // Analog input 1
#define TLA_CH_IN2              4       // Analog input 2
#define TLA_CH_VDC              0       // Supply voltage
#define TLA2528_I2C_ADDRESS     0x13

#endif
