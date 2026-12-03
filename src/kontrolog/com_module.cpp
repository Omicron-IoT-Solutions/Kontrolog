// Communication module of the Kontrolog boards, see kontrolog/com_module.h
#include "com_module.h"

void KlComModule::begin(HardwareSerial &port, int8_t rx_pin, int8_t tx_pin, uint32_t baud)
{
    _port = &port;
    _port->begin(baud, SERIAL_8N1, rx_pin, tx_pin);
}

void KlComModule::flush()
{
    if (_port == nullptr)
        return;
    while (_port->available())
        _port->read();
}

bool KlComModule::at(const char *cmd, String &answer, uint32_t timeout_ms, const char *until, const char *fail)
{
    answer = "";
    if (_port == nullptr)
        return false;
    flush();                                    // Only the answer to this command
    if (echo)
        Serial.printf("> %s\n", cmd);
    _port->print(cmd);
    _port->print("\r\n");
    return wait(answer, timeout_ms, until, fail);
}

bool KlComModule::wait(String &answer, uint32_t timeout_ms, const char *until, const char *fail)
{
    answer = "";
    if (_port == nullptr)
        return false;
    String line;
    uint32_t start = millis();
    while (millis() - start < timeout_ms) {
        while (_port->available()) {
            char c = _port->read();
            if (c != '\n') {
                if ((c >= ' ') && (c <= '~'))   // Text only: a raw downlink (+RX=) has any byte
                    line += c;
                continue;
            }
            line.trim();
            if (line.length() == 0)
                continue;
            if (echo)
                Serial.printf("< %s\n", line.c_str());
            if (answer.length() > 0)
                answer += '\n';
            answer += line;

            bool done = (until != nullptr) && (line.indexOf(until) >= 0);
            bool failed = (line.indexOf("ERROR") >= 0) || line.startsWith("AT_") ||
                          ((fail != nullptr) && (line.indexOf(fail) >= 0));
            line = "";
            if (done)
                return true;
            if (failed)
                return false;
        }
        delay(1);
    }
    return false;
}

String kl_com_field(const String &answer, const char *key)
{
    int start = answer.indexOf(key);
    if (start < 0)
        return String();
    start += strlen(key);
    int end = answer.indexOf('\n', start);
    String value = (end < 0) ? answer.substring(start) : answer.substring(start, end);
    value.trim();
    return value;
}
