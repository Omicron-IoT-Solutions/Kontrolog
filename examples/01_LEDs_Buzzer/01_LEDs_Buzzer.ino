// Kontrolog BSP example 01: RGB LED colors and buzzer.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>

const uint8_t colors[] = { BOARD_RGB_RED, BOARD_RGB_GREEN, BOARD_RGB_BLUE, BOARD_RGB_WHITE, BOARD_RGB_OFF };
const char *names[] = { "red", "green", "blue", "white", "off" };

void setup() {
  Serial.begin(115200);
  board_init();                       // Always first: pins, relays off, ADC
  Serial.printf("%s: LEDs and buzzer\n", BOARD_NAME);

  board_buzzer(true);                 // Short beep
  delay(200);
  board_buzzer(false);
}

void loop() {
  for (uint8_t i = 0; i < sizeof(colors); i++) {
    board_led_rgb(colors[i]);
    Serial.printf("RGB LED %s\n", names[i]);
    delay(1000);
  }
}
