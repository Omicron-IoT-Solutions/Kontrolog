// Conversions of the analog inputs of the Kontrolog boards (Mini IN1..IN2, MAX IN1..IN5), from the
// raw 12-bit ADC value (0..4095, e.g. board_analog_average()) to engineering units.
// Same formulas as the Kontrolog firmware. Board independent: no board selection needed.
#ifndef kontrolog_sensors_h
#define kontrolog_sensors_h

#include <stdint.h>

// 10K NTC thermistor (10K pull-up of the input). Range -50..120 C; NAN outside it
// (an input without sensor reads below -50 C).
float kl_ntc10k_celsius(uint16_t adc);

// 4..20 mA sensor (150 ohm burden, 10K pull-up of the input) [mA], 0 below the offset
float kl_current_mA(uint16_t adc);

// 0..10 V sensor (2.2K / 10K divider of the input) [V], 0 for negative values
float kl_voltage_0_10V(uint16_t adc);

// Dry contact on an analog input: true when closed (input pulled below half scale)
bool kl_dry_contact_closed(uint16_t adc);

// Supply voltage from the VDC channel (10K / 1.5K divider) [V]. The Mini firmware adds the 1.4 V
// of the input diode bridge when the board runs from an external supply (above 6 V).
float kl_supply_volts(uint16_t adc);

#endif
