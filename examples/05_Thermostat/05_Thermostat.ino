// Kontrolog BSP example 05: cooling thermostat. A 10K NTC on IN1 controls the relay OUT1 with a
// set point and a hysteresis; the RGB LED shows the state (blue = cooling, green = idle,
// red = sensor error, relay off for safety).
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>

const uint8_t SENSOR_INPUT = 1;       // IN1
const uint8_t RELAY_OUTPUT = 1;       // OUT1 (compressor)
const float SET_POINT_C = 4.0;        // Target temperature
const float HYSTERESIS_C = 1.5;       // Turns on above SET_POINT + HYSTERESIS, off below SET_POINT
const uint32_t MIN_OFF_MS = 60000;    // Compressor protection: time off before turning on again

bool cooling = false;
uint32_t off_since = 0;

void setup() {
  Serial.begin(115200);
  board_init();
  Serial.printf("%s: thermostat IN%d -> OUT%d, %.1f C +%.1f\n", BOARD_NAME, SENSOR_INPUT, RELAY_OUTPUT,
                SET_POINT_C, HYSTERESIS_C);
}

void loop() {
  float t = kl_ntc10k_celsius(board_analog_average(SENSOR_INPUT));

  if (isnan(t)) {                                     // No sensor: relay off
    cooling = false;
    board_led_rgb(BOARD_RGB_RED);
  } else if (!cooling && (t > SET_POINT_C + HYSTERESIS_C) && (millis() - off_since >= MIN_OFF_MS)) {
    cooling = true;
  } else if (cooling && (t < SET_POINT_C)) {
    cooling = false;
    off_since = millis();
  }

  board_output_set(RELAY_OUTPUT, cooling);
  if (!isnan(t))
    board_led_rgb(cooling ? BOARD_RGB_BLUE : BOARD_RGB_GREEN);
  Serial.printf("T = %s C, relay %s\n", isnan(t) ? "--" : String(t, 1).c_str(), cooling ? "on" : "off");
  delay(1000);
}
