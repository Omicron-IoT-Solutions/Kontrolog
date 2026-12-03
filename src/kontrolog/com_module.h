// Communication module of the Kontrolog boards (SJI LSM110A, Sigfox or LoRaWAN) on Serial1:
// AT commands and their answers.
//
//   KlComModule com;
//   kl_com_begin(com);                              // Serial1 9600 8N1, module restarted
//   String answer;
//   if (com.at("AT$ID", answer)) Serial.println(answer);
//
// Main commands of the LSM110A (https://github.com/Support-SJI/LSM110A):
//   AT+MODE=0 Sigfox, AT+MODE=1 LoRaWAN (then ATZ to restart the module)
//   Sigfox:  AT$ID, AT$PAC, AT$RC=<zone>, AT$SF=<hex>,<downlink 0/1>,<repeat>
//   LoRaWAN: AT+DEUI=?, AT+APPEUI=<hex>, AT+APPKEY=<hex>, AT+BAND=<band>, AT+JOIN=1,
//            AT+SEND=<port>:<confirmed 0/1>:<hex>
// The class itself is board independent: begin() takes the serial port and the pins.
#ifndef kontrolog_com_module_h
#define kontrolog_com_module_h

#include <Arduino.h>

class KlComModule {
public:
    void begin(HardwareSerial &port, int8_t rx_pin, int8_t tx_pin, uint32_t baud = 9600);

    // Sends cmd and collects the answer until a line contains `until` (true), an error line
    // ("...ERROR...", "AT_..." codes such as AT_RX_TIMEOUT, or a line that contains `fail`) or the
    // timeout (false). answer: the lines of the module, separated by '\n', without empty lines;
    // bytes that are not printable text are dropped.
    bool at(const char *cmd, String &answer, uint32_t timeout_ms = 1000, const char *until = "OK",
            const char *fail = nullptr);

    // Same, without sending a command: waits for an event of the module (e.g. a LoRaWAN downlink)
    bool wait(String &answer, uint32_t timeout_ms, const char *until, const char *fail = nullptr);

    void flush();                   // Discards what the module sent and was not read

    bool echo = false;              // Prints the dialogue on Serial: "> command", "< answer line"

private:
    HardwareSerial *_port = nullptr;
};

// Value after "<key>" in an answer, up to the end of its line, e.g. kl_com_field(answer, "+RX_H=")
String kl_com_field(const String &answer, const char *key);

// Communication module of the selected board (Serial1 and the pins of kontrolog/<board>/board_pins.h)
#ifdef BOARD_PIN_COM_EN
inline void kl_com_begin(KlComModule &com, uint32_t baud = 9600)
{
    com.begin(Serial1, BOARD_PIN_COM_RX, BOARD_PIN_COM_TX, baud);
    board_com_module_reset();
    delay(1500);                    // The module starts in about 1 s
    com.flush();
}
#endif

#endif
