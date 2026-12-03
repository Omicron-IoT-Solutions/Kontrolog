// Kontrolog BSP example 02: analog inputs as NTC temperature, 4-20 mA, 0-10 V or dry contact,
// and the supply voltage. Connect the sensor and read the line that matches it.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX (IN1..IN5 are analog).
#include <KontrologMini.h>

void setup() {
  Serial.begin(115200);
  board_init();
  Serial.printf("%s: analog inputs IN1..IN%d\n", BOARD_NAME, BOARD_AIN_INPUTS);
}

void loop() {
  for (uint8_t n = 1; n <= BOARD_AIN_INPUTS; n++) {
    uint16_t adc = board_analog_average(n);     // Analog input n = channel n
    float celsius = kl_ntc10k_celsius(adc);
    Serial.printf("IN%d raw %4u | NTC ", n, adc);
    if (isnan(celsius))
      Serial.print("  --  ");                  // No NTC (or out of -50..120 C)
    else
      Serial.printf("%5.1f C", celsius);
    Serial.printf(" | %5.2f mA | %5.2f V | contact %s\n",
                  kl_current_mA(adc), kl_voltage_0_10V(adc),
                  kl_dry_contact_closed(adc) ? "closed" : "open");
  }
  Serial.printf("Supply %.1f V\n\n", kl_supply_volts(board_analog_average(BOARD_AIN_VDC)));
  delay(2000);
}
