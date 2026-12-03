// Conversions of the analog inputs, see kontrolog/sensors.h
#include <math.h>
#include "sensors.h"

#define ADC_FULL_SCALE  4095.0
#define ADC_VREF        3.3

// Sum of 10 ADC readings of a 10K NTC at -50, -45 ... 120 C (35 points, 5 C apart)
static const uint16_t NTC_TABLE[35] = {
    40358, 40110, 39778, 39339, 38769, 38043, 37135, 36023, 34690, 33132,
    31356, 29387, 27261, 25030, 22750, 20480, 18276, 16182, 14234, 12452,
    10847, 9426, 8166, 7064, 6109, 5284, 4571, 3959, 3435, 2985, 2598, 2266,
    1981, 1736, 1525 };

float kl_ntc10k_celsius(uint16_t adc)
{
    uint32_t sum = (uint32_t)adc * 10;              // The table holds sums of 10 readings
    if ((sum > NTC_TABLE[0]) || (sum <= NTC_TABLE[34]))
        return NAN;                                 // Below -50 C (no sensor) or above 120 C

    int i = 0;
    while (sum <= NTC_TABLE[i + 1])                 // Interval [i, i+1] that holds the reading
        i++;
    float fraction = (float)(NTC_TABLE[i] - sum) / (float)(NTC_TABLE[i] - NTC_TABLE[i + 1]);
    return -50.0 + 5.0 * (i + fraction);            // Linear interpolation in the 5 C interval
}

float kl_current_mA(uint16_t adc)
{
    float volts = adc * ADC_VREF / ADC_FULL_SCALE;
    float mA = (volts - 0.0488) / 0.150;            // 0.0488 V from the pull-up current, 150 ohm burden
    return (mA < 0) ? 0 : mA;
}

float kl_voltage_0_10V(uint16_t adc)
{
    float volts = adc * ADC_VREF / ADC_FULL_SCALE;
    float v = 6.545 * volts - 3.3;                  // Divider and pull-up of the input
    return (v < 0) ? 0 : v;
}

bool kl_dry_contact_closed(uint16_t adc)
{
    return adc <= 2048;                             // Open contact: the pull-up keeps the input high
}

float kl_supply_volts(uint16_t adc)
{
    return adc * 11.5 * ADC_VREF / (1.5 * ADC_FULL_SCALE);
}
