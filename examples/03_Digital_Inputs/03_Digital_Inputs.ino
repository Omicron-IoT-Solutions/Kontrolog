// Kontrolog BSP example 03: digital inputs, level and pulse count (interrupt on the rising edge).
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX (IN6..IN8 are digital).
#include <KontrologMini.h>

volatile uint32_t pulses[BOARD_DIN_LAST + 1];

void IRAM_ATTR count_first()  { pulses[BOARD_DIN_FIRST]++; }
void IRAM_ATTR count_second() { pulses[BOARD_DIN_FIRST + 1]++; }
void IRAM_ATTR count_third()  { pulses[BOARD_DIN_FIRST + 2]++; }
void (*const handlers[3])() = { count_first, count_second, count_third };

void setup() {
  Serial.begin(115200);
  board_init();
  Serial.printf("%s: digital inputs IN%d..IN%d\n", BOARD_NAME, BOARD_DIN_FIRST, BOARD_DIN_LAST);
  for (uint8_t n = BOARD_DIN_FIRST; n <= BOARD_DIN_LAST; n++) {
    board_input_mode(n, BOARD_PULL_DOWN);       // The input reads 1 when it is driven high
    attachInterrupt(digitalPinToInterrupt(board_input_pin(n)), handlers[n - BOARD_DIN_FIRST], RISING);
  }
}

void loop() {
  for (uint8_t n = BOARD_DIN_FIRST; n <= BOARD_DIN_LAST; n++)
    Serial.printf("IN%d = %d (%lu pulses)   ", n, board_input_read(n), (unsigned long)pulses[n]);
  Serial.println();
  delay(1000);
}
