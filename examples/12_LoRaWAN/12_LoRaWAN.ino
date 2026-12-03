// Kontrolog BSP example 12: LoRaWAN (OTAA, class A) with the communication module of the
// Kontrolog (LSM110A), e.g. with The Things Network (TTN).
// - At start: LoRaWAN mode and band; prints the DevEUI and JoinEUI of the module. Register the
//   device in your network server with that DevEUI, let the server generate the AppKey and write
//   it below. The module comes with public default keys (JoinEUI 0101010101010101 and a default
//   AppKey): never use them in an installation.
// - Joins the network (retries every JOIN_RETRY_SECONDS).
// - Every SEND_MINUTES: sends a 7-byte frame with the readings on port DATA_PORT, see send_data().
// - A downlink queued in the network server arrives after an uplink (class A): 8 bytes = a
//   Kontrolog command (kontrolog/command.h). This sketch applies the OUT commands (group 12 =
//   OUT1, 13 = OUT2 ...; param 1 = state, like example 07) and sends the answer frame on port
//   ANSWER_PORT: F0 + command (accepted) or FE (rejected). The clock (22_1 = epoch UTC) sets the
//   time of the ESP32 and has no answer.
// The module needs its antenna. Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
// Never share or publish a sketch with your AppKey in it.
#include <KontrologMini.h>
#include <sys/time.h>

const int LORAWAN_BAND = 1;             // 1 AU915 (Latin America, Australia), 8 US915, 5 EU868
const char *JOIN_EUI = "";              // 16 hex digits from the network server ("" = keep the
const char *APP_KEY = "";               // 32 hex digits         values stored in the module)
const uint32_t SEND_MINUTES = 5;
const uint32_t JOIN_RETRY_SECONDS = 60;
const int DATA_PORT = 5;
const int ANSWER_PORT = 15;
const uint8_t OUTPUT_GROUP_FIRST = 12;  // Group of OUT1 (standard map of the Kontrolog protocol)
const uint8_t CLOCK_GROUP = 22;         // 22_1 = epoch UTC

KlComModule com;
bool joined;
uint32_t last_send, last_join;

// Clock command: sets the time of the ESP32; returns true when cmd is the clock (no answer)
bool set_clock(const kl_command_t &cmd) {
  if ((cmd.group != CLOCK_GROUP) || (cmd.param != 1))
    return false;
  timeval now = {(time_t)cmd.raw, 0};
  settimeofday(&now, nullptr);
  Serial.printf("Clock set: %ld (UTC)\n", (long)cmd.raw);
  return true;
}

// Applies a command; returns true when accepted
bool apply(const kl_command_t &cmd) {
  uint8_t out = cmd.group - OUTPUT_GROUP_FIRST + 1;
  if ((cmd.group >= OUTPUT_GROUP_FIRST) && (out <= BOARD_OUTPUTS) && (cmd.param == 1)) {
    if ((cmd.value != 0) && (cmd.value != 1))
      return false;                     // Out of range
    board_output_set(out, cmd.value == 1);
    Serial.printf("OUT%d %s\n", out, cmd.value == 1 ? "on" : "off");
    return true;
  }
  return false;                         // Not handled by this sketch
}

// "0102..." -> "01:02:...": the module takes the EUIs and keys as bytes separated by ':'
String with_colons(const char *hex) {
  String out;
  for (size_t i = 0; hex[i] != 0; i += 2) {
    if (i > 0)
      out += ':';
    out += hex[i];
    if (hex[i + 1] == 0)
      break;
    out += hex[i + 1];
  }
  return out;
}

// LoRaWAN mode, band and keys; true when the module answers
bool lorawan_setup() {
  String answer;
  char cmd[64];
  if (!com.at("AT", answer))
    return false;
  com.at("AT+MODE=1", answer, 1500);    // LoRaWAN mode (stored in the module)
  com.at("ATZ", answer, 4000, "BOOTALERT");   // Restart the module in that mode
  com.at("AT+VL=0", answer);            // No verbose messages
  snprintf(cmd, sizeof(cmd), "AT+BAND=%d", LORAWAN_BAND);
  com.at(cmd, answer);
  com.at("AT+CLASS=A", answer);
  com.at("AT+ADR=0", answer);           // Fixed data rate 3
  com.at("AT+DR=3", answer);
  com.at("AT+RX1DL=5000", answer);      // RX1 window 5 s after the uplink (TTN)
  com.at((LORAWAN_BAND == 5) ? "AT+TXP=7" : "AT+TXP=14", answer);     // Maximum power of the band
  if (strlen(JOIN_EUI) == 16) {
    snprintf(cmd, sizeof(cmd), "AT+APPEUI=%s", with_colons(JOIN_EUI).c_str());
    if (!com.at(cmd, answer))
      Serial.println("JoinEUI not accepted by the module");
  }
  if (strlen(APP_KEY) == 32) {
    snprintf(cmd, sizeof(cmd), "AT+APPKEY=%s", with_colons(APP_KEY).c_str());
    if (!com.at(cmd, answer))
      Serial.println("AppKey not accepted by the module");
  }
  if (com.at("AT+DEUI=?", answer))
    Serial.printf("DevEUI: %s\n", kl_com_field(answer, "").c_str());
  if (com.at("AT+APPEUI=?", answer))
    Serial.printf("JoinEUI: %s\n", kl_com_field(answer, "").c_str());
  return true;
}

bool lorawan_join() {
  String answer;
  Serial.println("Joining...");
  bool ok = com.at("AT+JOIN=1", answer, 30000, "JOINED", "JOIN FAILED");
  Serial.println(ok ? "Joined" : "Join failed: check the keys, the band and the gateway coverage");
  return ok;
}

// 8-byte downlink in the events of the module: the line "+EVT:RECV_UNCONFIRMED:<port>:<size>:<hex>"
// (data of the application; "+EVT:RX_1, PORT 0 ..." alone is a downlink of the network without data)
String downlink_of(const String &events) {
  int start = 0;
  while (start < (int)events.length()) {
    int end = start;
    while ((end < (int)events.length()) && (events[end] != ':') && (events[end] != '\n'))
      end++;
    String field = events.substring(start, end);
    field.trim();
    kl_command_t cmd;
    if ((field.length() == 2 * KL_COMMAND_FRAME_LEN) && kl_command_from_hex(field.c_str(), cmd))
      return field;
    start = end + 1;
  }
  return String();
}

// Sends hex on a port; then waits for a downlink (receive windows of class A).
// Returns the downlink (16 hex digits), empty when none.
String lorawan_send(int port, const char *hex) {
  char cmd[80];
  String answer;
  snprintf(cmd, sizeof(cmd), "AT+SEND=%d:0:%s", port, hex);
  Serial.printf("Send port %d: %s\n", port, hex);
  if (!com.at(cmd, answer, 5000)) {
    Serial.printf("Not sent: %s\n", answer.c_str());
    if (answer.indexOf("NO_NETWORK_JOINED") >= 0)
      joined = false;
    return String();
  }
  com.wait(answer, 8000, nullptr);      // Receive windows: RX1 5 s and RX2 6 s after the uplink
  return downlink_of(answer);
}

// Frame of this example (7 bytes): IN1 and IN2 raw readings (0..4095), supply voltage raw
// reading, outputs (bit n-1 = OUTn). Decode it in the payload formatter of your network server.
void send_data() {
  uint16_t in1 = board_analog_average(1), in2 = board_analog_average(2);
  uint16_t vdc = board_analog_average(BOARD_AIN_VDC);
  uint8_t outputs = 0;
  for (int n = 1; n <= BOARD_OUTPUTS; n++)
    outputs |= board_output_get(n) << (n - 1);
  uint8_t frame[7] = {(uint8_t)(in1 >> 8), (uint8_t)in1, (uint8_t)(in2 >> 8), (uint8_t)in2,
                      (uint8_t)(vdc >> 8), (uint8_t)vdc, outputs};
  char hex[2 * sizeof(frame) + 1];
  kl_hex_encode(frame, sizeof(frame), hex);

  String downlink_hex = lorawan_send(DATA_PORT, hex);
  while (downlink_hex.length() > 0) {
    kl_command_t cmd;
    kl_command_from_hex(downlink_hex.c_str(), cmd);
    Serial.printf("Downlink %s: group %d, param %d, value %g\n", downlink_hex.c_str(), cmd.group,
                  cmd.param, cmd.value);
    if (set_clock(cmd))
      break;
    uint8_t answer[KL_COMMAND_FRAME_LEN];
    char answer_hex[2 * KL_COMMAND_FRAME_LEN + 1];
    kl_command_answer(cmd, apply(cmd), answer);
    kl_hex_encode(answer, sizeof(answer), answer_hex);
    downlink_hex = lorawan_send(ANSWER_PORT, answer_hex);    // The next queued command, if any
  }
}

void setup() {
  Serial.begin(115200);
  board_init();
  kl_com_begin(com);
  com.echo = false;                     // true: print every AT command and answer
  Serial.printf("%s: LoRaWAN, band %d\n", BOARD_NAME, LORAWAN_BAND);
  while (!lorawan_setup()) {
    Serial.println("The communication module does not answer");
    delay(5000);
    kl_com_begin(com);
  }
}

void loop() {
  if (!joined) {
    if ((last_join == 0) || (millis() - last_join >= JOIN_RETRY_SECONDS * 1000UL)) {
      last_join = millis();
      joined = lorawan_join();
      if (joined) {
        send_data();
        last_send = millis();
      }
    }
    return;
  }
  if (millis() - last_send >= SEND_MINUTES * 60000UL) {
    last_send = millis();
    send_data();
  }
}
