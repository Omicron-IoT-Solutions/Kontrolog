// Kontrolog MAX hardware: pins and chip channels (from the generic MAX firmware, legacy/max).
// Only the board layer (src/boards/max) and the start of the serial ports use these numbers:
// the rest of the firmware uses the functions of include/board.h.
#ifndef board_pins_h
#define board_pins_h

#define BOARD_NAME              "Kontrolog MAX"
#define BOARD_KONTROLOG_MAX     1

// ---- Inputs and outputs (numbers of the protocol map)
#define BOARD_AIN_IN1           1       // board_analog_read() channels
#define BOARD_AIN_IN2           2
#define BOARD_AIN_IN3           3
#define BOARD_AIN_IN4           4
#define BOARD_AIN_IN5           5
#define BOARD_AIN_INPUTS        5       // IN1..IN5 are analog (BOARD_AIN_INn = n)
#define BOARD_AIN_VDC           9       // Supply voltage
#define BOARD_VDC_DIODE_DROP    0       // The generic MAX firmware did not compensate the diode bridge
#define BOARD_AIN_IAC           11      // AC current transformer (raw, sample it for the peak value)
#define BOARD_DIN_FIRST         6       // Digital inputs IN6..IN8
#define BOARD_DIN_LAST          8
#define BOARD_DIN_DISPLAY_MASK  ((1 << 6) | (1 << 7))  // IN7, IN8 are the external display port
#define BOARD_DS18B20_A_INPUT   6       // Inputs that accept a DS18B20 sensor, and their pins
#define BOARD_DS18B20_A_PIN     14
#define BOARD_DS18B20_B_INPUT   7
#define BOARD_DS18B20_B_PIN     13
#define BOARD_INPUTS            8       // IN1..IN8 (Ko.IN[1..8])
#define BOARD_ALARM_INPUTS      8       // Inputs with high / low alarms: IN1..IN8 (alarm code = input number)
#define BOARD_ALARM_CODE_VDC    9       // Alarm code of the DC voltage
#define BOARD_ALARM_CODE_VAC    10      // Alarm codes of the AC meter
#define BOARD_ALARM_CODE_IAC    11
#define BOARD_OUTPUTS           5       // OUT1..OUT5 relays (TLA2528 at 0x12)
#define BOARD_FRAME_LEN         24      // Uplink frame (LoRaWAN, WiFi); Sigfox sends bytes 0..11
#define BOARD_OUT_DISPLAY_MASK  0       // No output on the external display port

// ---- ESP32 GPIO
#define BOARD_PIN_LED_DATA      15      // Panel LEDs: shift register (data active low, 9 clocks)
#define BOARD_PIN_LED_CLOCK     25
#define BOARD_PIN_LED_OE        33      // Output enable, active low
#define BOARD_PIN_BUZZER        4       // Active high

#define BOARD_PIN_COM_EN        27      // Communication module (Sigfox / LoRa) enable
#define BOARD_PIN_COM_RX        35      // Serial1
#define BOARD_PIN_COM_TX        26

#define BOARD_PIN_IN6           14
#define BOARD_PIN_IN7           13      // Shared with the external display TX
#define BOARD_PIN_IN8           16      // Shared with the external display RX
#define BOARD_PIN_VAC           23      // AC voltage: digital pulse, its width gives the voltage

#define BOARD_PIN_RS485_EN      32      // RS-485 direction (high = transmit)
#define BOARD_PIN_RS485_TX      12      // Serial2
#define BOARD_PIN_RS485_RX      34

#define BOARD_PIN_I2C_SDA       18      // Both TLA2528
#define BOARD_PIN_I2C_SCL       19

#define BOARD_PIN_DISPLAY_RX    16      // External display port (Serial), see BOARD_PIN_IN8 / IN7
#define BOARD_PIN_DISPLAY_TX    13

#define BOARD_PINS_NOT_USED     {22, 21, 5, 17}     // Driven as outputs: no floating pins

// ---- Shift register bits of the panel LEDs
#define BOARD_LEDBIT_RED        0x01
#define BOARD_LEDBIT_BLUE       0x02
#define BOARD_LEDBIT_GREEN      0x04
#define BOARD_LEDBIT_REL1       0x08    // Relay n status: BOARD_LEDBIT_REL1 << (n - 1)

// ---- TLA2528 channels
#define TLA2528_I2C_ADDRESS_IN  0x13    // Analog inputs
#define TLA_CH_IN1              5
#define TLA_CH_IN2              4
#define TLA_CH_IN3              3
#define TLA_CH_IN4              2
#define TLA_CH_IN5              1
#define TLA_CH_VDC              0
#define TLA_CH_IAC              7

#define TLA2528_I2C_ADDRESS_OUT 0x12    // Relays
#define TLA_CH_REL1             5       // Relay n: TLA_CH_REL1 - (n - 1)

#endif
