// Modbus RTU master, see kontrolog/modbus_rtu.h
#include "modbus_rtu.h"

#define MAX_READ_REGISTERS   125
#define MAX_WRITE_REGISTERS  123

void KlModbusRtu::begin(HardwareSerial &port, uint32_t baud, int8_t rx_pin, int8_t tx_pin,
                        int8_t dir_pin, uint32_t config)
{
    _port = &port;
    _baud = baud;
    _dir_pin = dir_pin;
    if (_dir_pin >= 0) {
        pinMode(_dir_pin, OUTPUT);
        digitalWrite(_dir_pin, LOW);            // Receive
    }
    _port->begin(baud, config, rx_pin, tx_pin);
}

uint16_t KlModbusRtu::crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
    }
    return crc;                                 // Sent low byte first
}

const char *KlModbusRtu::errorText() const
{
    switch (_error) {
        case KL_MODBUS_OK:          return "ok";
        case KL_MODBUS_TIMEOUT:     return "no answer";
        case KL_MODBUS_CRC:         return "CRC error";
        case KL_MODBUS_EXCEPTION:   return "exception";
        case KL_MODBUS_BAD_ANSWER:  return "unexpected answer";
        default:                    return "bad request";
    }
}

// Sends _buf[0..request_len-1] (CRC appended here) and reads the answer into _buf.
// answer_len: length of a normal answer, CRC included.
bool KlModbusRtu::transaction(size_t request_len, size_t answer_len)
{
    _exception = 0;
    if (_port == nullptr) {
        _error = KL_MODBUS_BAD_REQUEST;
        return false;
    }
    uint8_t slave = _buf[0], function = _buf[1];
    uint16_t crc = crc16(_buf, request_len);
    _buf[request_len++] = crc & 0xFF;
    _buf[request_len++] = crc >> 8;

    while (_port->available())                  // Drop old bytes (noise, late answers)
        _port->read();
    if (_dir_pin >= 0)
        digitalWrite(_dir_pin, HIGH);           // Transmit
    _port->write(_buf, request_len);
    _port->flush();                             // Wait until the last bit is out
    if (_dir_pin >= 0)
        digitalWrite(_dir_pin, LOW);            // Receive

    // Read until the expected length, an exception (5 bytes) or no byte for the timeout. Not by
    // the 3.5 character silence: the ESP32 UART hands the bytes over in blocks.
    uint32_t last = millis();
    size_t n = 0;
    while ((n < answer_len) && (millis() - last <= _timeout_ms)) {
        if (_port->available()) {
            _buf[n++] = _port->read();
            last = millis();
            if ((n == 5) && (_buf[1] == (function | 0x80)))
                break;                          // Exception answer
        } else {
            delay(1);
        }
    }

    if (n == 0) {
        _error = KL_MODBUS_TIMEOUT;
        return false;
    }
    if ((n < 5) || (crc16(_buf, n - 2) != (uint16_t)(_buf[n - 2] | (_buf[n - 1] << 8)))) {
        _error = KL_MODBUS_CRC;
        return false;
    }
    if (_buf[0] != slave) {
        _error = KL_MODBUS_BAD_ANSWER;
        return false;
    }
    if (_buf[1] == (function | 0x80)) {
        _exception = _buf[2];
        _error = KL_MODBUS_EXCEPTION;
        return false;
    }
    if ((_buf[1] != function) || (n != answer_len)) {
        _error = KL_MODBUS_BAD_ANSWER;
        return false;
    }
    _error = KL_MODBUS_OK;
    return true;
}

bool KlModbusRtu::readRegisters(uint8_t function, uint8_t slave, uint16_t address, uint16_t count,
                                uint16_t *regs)
{
    if ((count == 0) || (count > MAX_READ_REGISTERS) || (regs == nullptr)) {
        _error = KL_MODBUS_BAD_REQUEST;
        return false;
    }
    _buf[0] = slave;
    _buf[1] = function;
    _buf[2] = address >> 8;
    _buf[3] = address & 0xFF;
    _buf[4] = count >> 8;
    _buf[5] = count & 0xFF;
    if (!transaction(6, 5 + 2 * count))         // slave, function, byte count, data, CRC
        return false;
    if (_buf[2] != 2 * count) {
        _error = KL_MODBUS_BAD_ANSWER;
        return false;
    }
    for (uint16_t i = 0; i < count; i++)
        regs[i] = ((uint16_t)_buf[3 + 2 * i] << 8) | _buf[4 + 2 * i];
    return true;
}

bool KlModbusRtu::readHolding(uint8_t slave, uint16_t address, uint16_t count, uint16_t *regs)
{
    return readRegisters(0x03, slave, address, count, regs);
}

bool KlModbusRtu::readInput(uint8_t slave, uint16_t address, uint16_t count, uint16_t *regs)
{
    return readRegisters(0x04, slave, address, count, regs);
}

bool KlModbusRtu::writeSingle(uint8_t slave, uint16_t address, uint16_t value)
{
    _buf[0] = slave;
    _buf[1] = 0x06;
    _buf[2] = address >> 8;
    _buf[3] = address & 0xFF;
    _buf[4] = value >> 8;
    _buf[5] = value & 0xFF;
    return transaction(6, 8);                   // The answer echoes the request
}

bool KlModbusRtu::writeMultiple(uint8_t slave, uint16_t address, uint16_t count, const uint16_t *values)
{
    if ((count == 0) || (count > MAX_WRITE_REGISTERS) || (values == nullptr)) {
        _error = KL_MODBUS_BAD_REQUEST;
        return false;
    }
    _buf[0] = slave;
    _buf[1] = 0x10;
    _buf[2] = address >> 8;
    _buf[3] = address & 0xFF;
    _buf[4] = count >> 8;
    _buf[5] = count & 0xFF;
    _buf[6] = 2 * count;
    for (uint16_t i = 0; i < count; i++) {
        _buf[7 + 2 * i] = values[i] >> 8;
        _buf[8 + 2 * i] = values[i] & 0xFF;
    }
    return transaction(7 + 2 * count, 8);       // slave, function, address, count, CRC
}
