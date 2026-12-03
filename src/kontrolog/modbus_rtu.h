// Modbus RTU master on the RS-485 port of the Kontrolog boards: read and write the registers of
// sensors, meters and drives. Functions 03 (read holding registers), 04 (read input registers),
// 06 (write single register) and 16 (write multiple registers), with CRC check.
//
//   KlModbusRtu modbus;
//   kl_modbus_begin(modbus, 9600);                  // RS-485 port of the board, 8N1
//   uint16_t regs[2];
//   if (modbus.readHolding(1, 0x0000, 2, regs)) ... // slave 1, registers 0 and 1
//
// The class itself is board independent: begin() takes the serial port and the pins.
#ifndef kontrolog_modbus_rtu_h
#define kontrolog_modbus_rtu_h

#include <Arduino.h>

enum kl_modbus_error_t {
    KL_MODBUS_OK = 0,
    KL_MODBUS_TIMEOUT,          // No answer: wrong address, baud rate, wiring (A/B) or slave off
    KL_MODBUS_CRC,              // Answer with a wrong CRC: noise, missing termination
    KL_MODBUS_EXCEPTION,        // The slave answered an exception, see exception()
    KL_MODBUS_BAD_ANSWER,       // Answer from another slave or function, or of a wrong length
    KL_MODBUS_BAD_REQUEST       // Invalid arguments (e.g. more than 125 registers)
};

class KlModbusRtu {
public:
    // port: e.g. Serial2; config: SERIAL_8N1, SERIAL_8E1...; dir_pin: RS-485 direction (high = transmit)
    void begin(HardwareSerial &port, uint32_t baud, int8_t rx_pin, int8_t tx_pin, int8_t dir_pin,
               uint32_t config = SERIAL_8N1);
    void setTimeout(uint16_t ms) { _timeout_ms = ms; }      // Wait for the answer (and between its bytes), default 300 ms

    bool readHolding(uint8_t slave, uint16_t address, uint16_t count, uint16_t *regs);    // 03
    bool readInput(uint8_t slave, uint16_t address, uint16_t count, uint16_t *regs);      // 04
    bool writeSingle(uint8_t slave, uint16_t address, uint16_t value);                    // 06
    bool writeMultiple(uint8_t slave, uint16_t address, uint16_t count, const uint16_t *values); // 16

    uint8_t error() const { return _error; }                // kl_modbus_error_t of the last request
    uint8_t exception() const { return _exception; }        // Exception code: 1 function, 2 address, 3 value...
    const char *errorText() const;

    static uint16_t crc16(const uint8_t *data, size_t len);

private:
    bool readRegisters(uint8_t function, uint8_t slave, uint16_t address, uint16_t count, uint16_t *regs);
    bool transaction(size_t request_len, size_t answer_len);
    HardwareSerial *_port = nullptr;
    int8_t _dir_pin = -1;
    uint32_t _baud = 9600;
    uint16_t _timeout_ms = 300;
    uint8_t _error = KL_MODBUS_OK;
    uint8_t _exception = 0;
    uint8_t _buf[256];
};

// Two registers -> 32-bit values. Word order: first register = high word (ABCD, the most common);
// pass swap = true for devices that send the low word first (CDAB).
inline uint32_t kl_modbus_u32(const uint16_t *regs, bool swap = false)
{
    return swap ? ((uint32_t)regs[1] << 16) | regs[0] : ((uint32_t)regs[0] << 16) | regs[1];
}
inline int32_t kl_modbus_i32(const uint16_t *regs, bool swap = false)
{
    return (int32_t)kl_modbus_u32(regs, swap);
}
inline float kl_modbus_float(const uint16_t *regs, bool swap = false)
{
    uint32_t u = kl_modbus_u32(regs, swap);
    float f;
    memcpy(&f, &u, sizeof(f));
    return f;
}

// RS-485 port of the selected board (Serial2 and the pins of kontrolog/<board>/board_pins.h)
#ifdef BOARD_PIN_RS485_EN
inline void kl_modbus_begin(KlModbusRtu &modbus, uint32_t baud, uint32_t config = SERIAL_8N1)
{
    modbus.begin(Serial2, baud, BOARD_PIN_RS485_RX, BOARD_PIN_RS485_TX, BOARD_PIN_RS485_EN, config);
}
#endif

#endif
