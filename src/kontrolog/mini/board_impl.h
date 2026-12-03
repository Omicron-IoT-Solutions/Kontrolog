// Board layer (HAL) of the Kontrolog Mini, see kontrolog/board.h.
// Header only (inline functions): the board is chosen by the sketch (#include <KontrologMini.h>),
// which also works in the Arduino IDE, where a library cannot get build options.
#ifndef kontrolog_mini_board_impl_h
#define kontrolog_mini_board_impl_h

#include <Wire.h>
#include "../tla2528/tla2528.h"
#include "../tla2528/TLA2528_C.h"

// GPIO4 is the digital output OUT3. 0: the program uses GPIO4 / GPIO16 (expansion port) for its
// own serial port, and the board layer leaves GPIO4 alone.
#ifndef KL_BOARD_OUT3
#define KL_BOARD_OUT3 1
#endif

namespace kontrolog_mini {

inline TLA2528Class &tla(void)                  // ADC and relays OUT1 / OUT2 (I2C)
{
    static TwoWire bus(0);
    static TLA2528Class chip(bus, TLA2528_I2C_ADDRESS);
    return chip;
}

inline bool *output_state(void)                 // Last value set, index = output number
{
    static bool state[BOARD_OUTPUTS + 1];
    return state;
}

inline int led_pin(uint8_t led)
{
    switch (led)
        {
        case BOARD_LED_RED:   return BOARD_PIN_LED_RED;
        case BOARD_LED_GREEN: return BOARD_PIN_LED_GREEN;
        case BOARD_LED_BLUE:  return BOARD_PIN_LED_BLUE;
        case BOARD_LED_AUX:   return BOARD_PIN_LED_AUX;
        default:              return -1;
        }
}

} // namespace kontrolog_mini

inline void board_init(void)
{
    pinMode(BOARD_PIN_LED_RED, OUTPUT);
    pinMode(BOARD_PIN_LED_GREEN, OUTPUT);
    pinMode(BOARD_PIN_LED_BLUE, OUTPUT);
    pinMode(BOARD_PIN_LED_AUX, OUTPUT);
    pinMode(BOARD_PIN_BUZZER, OUTPUT);
    board_led(BOARD_LED_AUX, false);
#if KL_BOARD_OUT3
    pinMode(BOARD_PIN_OUT3, OUTPUT);            // OUT3 (the external display reconfigures it as its Rx)
#endif
    pinMode(BOARD_PIN_COM_EN, OUTPUT);
    pinMode(BOARD_PIN_RS485_EN, OUTPUT);
    board_rs485_tx(false);

    TLA2528Class &chip = kontrolog_mini::tla();
    chip.bus().begin(BOARD_PIN_I2C_SDA, BOARD_PIN_I2C_SCL, 100000);
    chip.reset();
    chip.pinModeIO(TLA_CH_IN1, ANALOG);         // Analog inputs
    chip.pinModeIO(TLA_CH_IN2, ANALOG);
    chip.pinModeIO(TLA_CH_VDC, ANALOG);
    chip.pinModeIO(TLA_CH_REL1, OUTPUT);        // Relays OUT1 / OUT2
    chip.pinModeIO(TLA_CH_REL2, OUTPUT);
}

inline uint16_t board_analog_read(uint8_t ch)
{
    switch (ch)
        {
        case BOARD_AIN_IN1: return kontrolog_mini::tla().analogReadIO(TLA_CH_IN1);
        case BOARD_AIN_IN2: return kontrolog_mini::tla().analogReadIO(TLA_CH_IN2);
        case BOARD_AIN_VDC: return kontrolog_mini::tla().analogReadIO(TLA_CH_VDC);
        default:            return 0;
        }
}

inline int board_input_pin(uint8_t n)
{
    switch (n)
        {
        case 3:  return BOARD_PIN_IN3;
        case 4:  return BOARD_PIN_IN4;
        case 5:  return BOARD_PIN_IN5;
        default: return -1;
        }
}

inline void board_input_mode(uint8_t n, uint8_t pull)
{
    int pin = board_input_pin(n);
    if (pin < 0)
        return;
    if (pull == BOARD_PULL_UP)
        pinMode(pin, INPUT_PULLUP);
    else if (pull == BOARD_PULL_DOWN)
        pinMode(pin, INPUT_PULLDOWN);
    else
        pinMode(pin, INPUT);
}

inline int board_input_read(uint8_t n)
{
    int pin = board_input_pin(n);
    return (pin < 0) ? 0 : digitalRead(pin);
}

inline void board_output_set(uint8_t n, bool on)
{
    if ((n < 1) || (n > BOARD_OUTPUTS))
        return;
    kontrolog_mini::output_state()[n] = on;
    if (n == 1)
        kontrolog_mini::tla().digitalWriteIO(TLA_CH_REL1, on);
    else if (n == 2)
        kontrolog_mini::tla().digitalWriteIO(TLA_CH_REL2, on);
#if KL_BOARD_OUT3
    else
        digitalWrite(BOARD_PIN_OUT3, on);
#endif
}

inline bool board_output_get(uint8_t n)
{
    return ((n >= 1) && (n <= BOARD_OUTPUTS)) ? kontrolog_mini::output_state()[n] : false;
}

inline void board_led(uint8_t led, bool on)
{
    int pin = kontrolog_mini::led_pin(led);
    if (pin >= 0)
        digitalWrite(pin, on ? LOW : HIGH);     // Active low
}

inline void board_led_rgb(uint8_t color)
{
    board_led(BOARD_LED_RED, color & BOARD_RGB_RED);
    board_led(BOARD_LED_GREEN, color & BOARD_RGB_GREEN);
    board_led(BOARD_LED_BLUE, color & BOARD_RGB_BLUE);
}

inline void board_buzzer(bool on)
{
    digitalWrite(BOARD_PIN_BUZZER, on ? HIGH : LOW);
}

inline void board_com_module_reset(void)
{
    digitalWrite(BOARD_PIN_COM_EN, LOW);        // Low pulse of 10 ms
    delay(10);
    digitalWrite(BOARD_PIN_COM_EN, HIGH);
}

inline void board_rs485_tx(bool tx)
{
    digitalWrite(BOARD_PIN_RS485_EN, tx ? HIGH : LOW);
}

#endif
