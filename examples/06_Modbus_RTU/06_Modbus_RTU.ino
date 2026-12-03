// Kontrolog BSP example 06: Modbus RTU master on the RS-485 port (terminals A and B).
// Reads registers of a sensor, meter or drive every 2 s and shows them as 16-bit, 32-bit and
// float values. Set the slave address, baud rate and registers of your device below.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>

const uint32_t BAUD         = 9600;     // 8N1; for 8E1 pass SERIAL_8E1 to kl_modbus_begin()
const uint8_t  SLAVE        = 1;        // Modbus address of the device
const uint16_t FIRST_REG    = 0x0000;   // First register (protocol address, starts at 0)
const uint16_t REG_COUNT    = 2;
const bool     INPUT_REGS   = false;    // true: function 04 (input registers); false: 03 (holding)

KlModbusRtu modbus;

void setup() {
  Serial.begin(115200);
  board_init();
  kl_modbus_begin(modbus, BAUD);        // RS-485 port of the board
  Serial.printf("%s: Modbus RTU master, slave %d, %lu baud\n", BOARD_NAME, SLAVE, (unsigned long)BAUD);
}

void loop() {
  uint16_t regs[REG_COUNT];
  bool ok = INPUT_REGS ? modbus.readInput(SLAVE, FIRST_REG, REG_COUNT, regs)
                       : modbus.readHolding(SLAVE, FIRST_REG, REG_COUNT, regs);
  if (ok) {
    board_led_rgb(BOARD_RGB_GREEN);
    for (uint16_t i = 0; i < REG_COUNT; i++)
      Serial.printf("reg %u = %u (%d)\n", FIRST_REG + i, regs[i], (int16_t)regs[i]);
    if (REG_COUNT >= 2)                  // The first two registers as one 32-bit value
      Serial.printf("  as int32 %ld | float %g\n", (long)kl_modbus_i32(regs), kl_modbus_float(regs));
  } else {
    board_led_rgb(BOARD_RGB_RED);
    Serial.printf("Modbus error: %s", modbus.errorText());
    if (modbus.error() == KL_MODBUS_EXCEPTION)
      Serial.printf(" %d", modbus.exception());
    Serial.println();
  }
  delay(2000);
}
