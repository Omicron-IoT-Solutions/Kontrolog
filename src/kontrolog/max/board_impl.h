// Board layer (HAL) of the Kontrolog MAX, see kontrolog/board.h.
// Header only (inline functions): the board is chosen by the sketch (#include <KontrologMax.h>).
// Hardware taken from the generic MAX firmware (legacy/max); not yet tested on a MAX with this code.
#ifndef kontrolog_max_board_impl_h
#define kontrolog_max_board_impl_h

#include <Wire.h>
#include "../tla2528/tla2528.h"
#include "../tla2528/TLA2528_C.h"

namespace kontrolog_max {

inline TwoWire &bus(void)                       // I2C of both TLA2528
{
    static TwoWire wire(0);
    return wire;
}

inline TLA2528Class &tla_in(void)               // Analog inputs, VDC, IAC
{
    static TLA2528Class chip(bus(), TLA2528_I2C_ADDRESS_IN);
    return chip;
}

inline TLA2528Class &tla_out(void)              // Relays OUT1..OUT5
{
    static TLA2528Class chip(bus(), TLA2528_I2C_ADDRESS_OUT);
    return chip;
}

inline bool *output_state(void)                 // Last value set, index = output number
{
    static bool state[BOARD_OUTPUTS + 1];
    return state;
}

inline uint8_t &led_bits(void)                  // Panel LEDs, BOARD_LEDBIT_* (1 = on)
{
    static uint8_t bits;
    return bits;
}

inline uint8_t ain_channel(uint8_t n)           // TLA2528 channel of analog input 1..5
{
    static const uint8_t channel[] = { 0, TLA_CH_IN1, TLA_CH_IN2, TLA_CH_IN3, TLA_CH_IN4, TLA_CH_IN5 };
    return channel[n];
}

// Shift the LED bits into the register: MSB first, data active low, 9 clocks (as legacy/max)
inline void led_flush(void)
{
    uint8_t bits = led_bits();

    digitalWrite(BOARD_PIN_LED_OE, HIGH);       // Outputs off while shifting
    digitalWrite(BOARD_PIN_LED_CLOCK, LOW);
    for (int i = 0; i < 9; i++)
        {
        digitalWrite(BOARD_PIN_LED_DATA, (bits & 0x80) ? LOW : HIGH);
        bits <<= 1;
        digitalWrite(BOARD_PIN_LED_CLOCK, HIGH);
        delayMicroseconds(4);
        digitalWrite(BOARD_PIN_LED_CLOCK, LOW);
        }
    digitalWrite(BOARD_PIN_LED_OE, LOW);        // Outputs on
}

inline void led_set(uint8_t mask, uint8_t value)    // Change the bits of mask to value, refresh if changed
{
    uint8_t old = led_bits();
    led_bits() = (old & ~mask) | (value & mask);
    if (led_bits() != old)
        led_flush();
}

} // namespace kontrolog_max

inline void board_init(void)
{
    static const int not_used[] = BOARD_PINS_NOT_USED;

    pinMode(BOARD_PIN_LED_OE, OUTPUT);
    pinMode(BOARD_PIN_LED_CLOCK, OUTPUT);
    pinMode(BOARD_PIN_LED_DATA, OUTPUT);
    pinMode(BOARD_PIN_BUZZER, OUTPUT);
    pinMode(BOARD_PIN_VAC, INPUT);
    for (unsigned i = 0; i < sizeof(not_used) / sizeof(not_used[0]); i++)
        pinMode(not_used[i], OUTPUT);
    kontrolog_max::led_bits() = 0;
    kontrolog_max::led_flush();                 // All LEDs off
    pinMode(BOARD_PIN_COM_EN, OUTPUT);
    pinMode(BOARD_PIN_RS485_EN, OUTPUT);
    board_rs485_tx(false);

    kontrolog_max::bus().begin(BOARD_PIN_I2C_SDA, BOARD_PIN_I2C_SCL, 100000);
    TLA2528Class &in = kontrolog_max::tla_in();
    in.reset();
    for (int n = 1; n <= 5; n++)
        in.pinModeIO(kontrolog_max::ain_channel(n), ANALOG);
    in.pinModeIO(TLA_CH_VDC, ANALOG);
    in.pinModeIO(TLA_CH_IAC, ANALOG);
    TLA2528Class &out = kontrolog_max::tla_out();
    out.reset();
    for (int n = 1; n <= BOARD_OUTPUTS; n++)
        out.pinModeIO(TLA_CH_REL1 - (n - 1), OUTPUT);
}

inline uint16_t board_analog_read(uint8_t ch)
{
    if ((ch >= BOARD_AIN_IN1) && (ch <= BOARD_AIN_IN5))
        return kontrolog_max::tla_in().analogReadIO(kontrolog_max::ain_channel(ch));
    if (ch == BOARD_AIN_VDC)
        return kontrolog_max::tla_in().analogReadIO(TLA_CH_VDC);
    if (ch == BOARD_AIN_IAC)
        return kontrolog_max::tla_in().analogReadIO(TLA_CH_IAC);
    return 0;
}

inline int board_input_pin(uint8_t n)
{
    switch (n)
        {
        case 6:  return BOARD_PIN_IN6;
        case 7:  return BOARD_PIN_IN7;
        case 8:  return BOARD_PIN_IN8;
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
    kontrolog_max::output_state()[n] = on;
    kontrolog_max::tla_out().digitalWriteIO(TLA_CH_REL1 - (n - 1), on);
    uint8_t bit = BOARD_LEDBIT_REL1 << (n - 1);
    kontrolog_max::led_set(bit, on ? bit : 0);  // Relay status LED
}

inline bool board_output_get(uint8_t n)
{
    return ((n >= 1) && (n <= BOARD_OUTPUTS)) ? kontrolog_max::output_state()[n] : false;
}

inline void board_led(uint8_t led, bool on)
{
    uint8_t bit;
    switch (led)
        {
        case BOARD_LED_RED:   bit = BOARD_LEDBIT_RED;   break;
        case BOARD_LED_GREEN: bit = BOARD_LEDBIT_GREEN; break;
        case BOARD_LED_BLUE:  bit = BOARD_LEDBIT_BLUE;  break;
        default:              return;   // No LED 2 on the MAX: each relay has its own status LED
        }
    kontrolog_max::led_set(bit, on ? bit : 0);
}

inline void board_led_rgb(uint8_t color)
{
    uint8_t bits = 0;
    if (color & BOARD_RGB_RED)
        bits |= BOARD_LEDBIT_RED;
    if (color & BOARD_RGB_GREEN)
        bits |= BOARD_LEDBIT_GREEN;
    if (color & BOARD_RGB_BLUE)
        bits |= BOARD_LEDBIT_BLUE;
    kontrolog_max::led_set(BOARD_LEDBIT_RED | BOARD_LEDBIT_GREEN | BOARD_LEDBIT_BLUE, bits);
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
