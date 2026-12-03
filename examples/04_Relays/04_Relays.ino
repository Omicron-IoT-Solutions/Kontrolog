// Kontrolog BSP example 04: outputs, one after the other (relays OUT1..OUTn).
// On the Mini OUT3 is a digital output; on the MAX every relay has its status LED.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX (OUT1..OUT5).
#include <KontrologMini.h>

void setup() {
  Serial.begin(115200);
  board_init();                       // All outputs off
  Serial.printf("%s: %d outputs\n", BOARD_NAME, BOARD_OUTPUTS);
}

void loop() {
  for (uint8_t n = 1; n <= BOARD_OUTPUTS; n++) {
    board_output_set(n, true);
    Serial.printf("OUT%d on\n", n);
    delay(2000);
    board_output_set(n, false);
    Serial.printf("OUT%d off\n", n);
    delay(500);
  }
}
