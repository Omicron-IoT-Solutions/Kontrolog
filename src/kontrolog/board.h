// Board layer (HAL): the same functions on every Kontrolog board.
//
// Only the board layer knows the pins and chips of the hardware: the firmware, the BSP examples
// and the OpenPLC glue use these functions. Each board implements them in kontrolog/<board>/
// (board_pins.h + board_impl.h, header only). The board is selected with KONTROLOG_MINI or
// KONTROLOG_MAX: a sketch includes <KontrologMini.h> or <KontrologMax.h>; PlatformIO projects may
// also pass -D KONTROLOG_MINI / -D KONTROLOG_MAX.
//
// Numbers follow the standard protocol map (docs/protocol_spec.md A2): inputs are IN1..INn
// (n = protocol group), VDC = 9, outputs are OUT1..OUTn.
#ifndef kontrolog_board_h
#define kontrolog_board_h

#include <Arduino.h>

#if defined(KONTROLOG_MINI) && defined(KONTROLOG_MAX)
#error "Select only one Kontrolog board"
#elif defined(KONTROLOG_MINI)
#include "mini/board_pins.h"
#elif defined(KONTROLOG_MAX)
#include "max/board_pins.h"
#else
#error "Select the Kontrolog board: #include <KontrologMini.h> or <KontrologMax.h> (PlatformIO: -D KONTROLOG_MINI or -D KONTROLOG_MAX)"
#endif

enum board_led_t {                  // Single LEDs, board_led()
    BOARD_LED_RED,
    BOARD_LED_GREEN,
    BOARD_LED_BLUE,
    BOARD_LED_AUX                   // Mini: LED 2 (relay 2 status)
};

enum board_pull_t {                 // Digital input bias, board_input_mode()
    BOARD_PULL_NONE,
    BOARD_PULL_UP,
    BOARD_PULL_DOWN
};

// RGB LED colors for board_led_rgb(): bit mask
#define BOARD_RGB_OFF    0x00
#define BOARD_RGB_RED    0x01
#define BOARD_RGB_GREEN  0x02
#define BOARD_RGB_BLUE   0x04
#define BOARD_RGB_WHITE  (BOARD_RGB_RED | BOARD_RGB_GREEN | BOARD_RGB_BLUE)

// Start the hardware: GPIO directions, LEDs and buzzer off, RS-485 in Rx, ADC chip and the
// relays it drives. Call it first in setup(), after Serial.begin().
inline void board_init(void);

// Analog inputs: raw value of the ADC (no scaling), ch = BOARD_AIN_*. 0 for a channel the board has not.
inline uint16_t board_analog_read(uint8_t ch);

// Digital inputs n = BOARD_DIN_FIRST..BOARD_DIN_LAST
inline void board_input_mode(uint8_t n, uint8_t pull);     // pull = board_pull_t
inline int  board_input_read(uint8_t n);                   // 0 / 1
inline int  board_input_pin(uint8_t n);                    // GPIO (pulse counters, interrupts, OneWire), -1 if none

// Outputs n = 1..BOARD_OUTPUTS (relays and digital outputs)
inline void board_output_set(uint8_t n, bool on);
inline bool board_output_get(uint8_t n);                   // Last value set

// Indicators
inline void board_led(uint8_t led, bool on);               // led = board_led_t; polarity handled inside
inline void board_led_rgb(uint8_t color);                  // color = BOARD_RGB_* mask
inline void board_buzzer(bool on);

// Communications
inline void board_com_module_reset(void);                  // Restart the Sigfox / LoRa module (enable pulse)
inline void board_rs485_tx(bool tx);                       // RS-485 direction: true = transmit, false = receive

// Implementation of the selected board (inline functions)
#if defined(KONTROLOG_MINI)
#include "mini/board_impl.h"
#else
#include "max/board_impl.h"
#endif

// Average of several readings of an analog channel (raw 12-bit value), e.g. for kontrolog/sensors.h
inline uint16_t board_analog_average(uint8_t ch, uint8_t samples = 10)
{
    uint32_t sum = 0;
    for (uint8_t i = 0; i < samples; i++)
        sum += board_analog_read(ch);
    return (samples > 0) ? (uint16_t)(sum / samples) : 0;
}

#endif
