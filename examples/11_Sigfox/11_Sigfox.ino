// Kontrolog BSP example 11: Sigfox with the communication module of the Kontrolog (LSM110A).
// - At start: Sigfox mode and radio zone; prints the device ID and PAC (register the device in
//   the Sigfox backend with them).
// - Every SEND_MINUTES: sends a 7-byte frame with the readings, see send_data().
// - The first frame and then one of every DOWNLINK_EVERY frames ask for a downlink: the backend
//   (callback BIDIR) answers 8 bytes = a Kontrolog command (kontrolog/command.h). This sketch
//   applies the OUT commands (group 12 = OUT1, 13 = OUT2 ...; param 1 = state, like example 07)
//   and sends the answer frame: F0 + command (accepted) or FE (rejected). The clock (22_1 = epoch
//   UTC, sent by the Kontrolog downlink function when no command is waiting) sets the time of
//   the ESP32 and has no answer.
// Sigfox limits: 140 uplinks and 4 downlinks a day (SEND_MINUTES >= 11; with 15 minutes and a
// downlink every 24 frames: 96 uplinks and 4 downlinks a day).
// The module needs its antenna. Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>
#include <sys/time.h>

const int SIGFOX_ZONE = 4;              // 4 RC4 Latin America, Australia, NZ; 2 RC2 USA, Canada,
                                        // Mexico, Brazil; 1 RC1 Europe
const uint32_t SEND_MINUTES = 15;
const int DOWNLINK_EVERY = 24;          // Frames per downlink request
const uint8_t OUTPUT_GROUP_FIRST = 12;  // Group of OUT1 (standard map of the Kontrolog protocol)
const uint8_t CLOCK_GROUP = 22;         // 22_1 = epoch UTC

KlComModule com;
uint32_t last_send;
int frames;
bool ask_downlink = true;               // The first frame asks for a downlink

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

// Sigfox mode and radio zone; true when the module answers
bool sigfox_setup() {
  String answer;
  if (!com.at("AT", answer))
    return false;
  com.at("AT+MODE=0", answer, 1500);    // Sigfox mode (stored in the module)
  com.at("ATZ", answer, 4000, "BOOTALERT");   // Restart the module in that mode
  com.at("AT+VL=0", answer);            // No verbose messages

  com.at("AT$RC=?", answer);
  if (answer.toInt() != SIGFOX_ZONE) {
    char cmd[16];
    snprintf(cmd, sizeof(cmd), "AT$RC=%d", SIGFOX_ZONE);
    com.at(cmd, answer);
    com.at((SIGFOX_ZONE == 1) ? "ATS302=15" : "ATS302=22", answer);   // Radio power of the zone
  }
  if (com.at("AT$ID", answer))
    Serial.printf("Sigfox ID: %s\n", kl_com_field(answer, "").c_str());
  if (com.at("AT$PAC", answer))
    Serial.printf("PAC: %s\n", kl_com_field(answer, "").c_str());
  return true;
}

// Sends hex (up to 12 bytes); with downlink, waits for the answer of the backend (about 50 s).
// Returns true when sent; downlink_hex = the 16 hex digits received, empty when none.
bool sigfox_send(const char *hex, bool downlink, String &downlink_hex) {
  char cmd[48];
  String answer;
  snprintf(cmd, sizeof(cmd), "AT$SF=%s,%d,1", hex, downlink ? 1 : 0);
  Serial.printf("Send %s%s\n", hex, downlink ? " (downlink request)" : "");
  bool ok = com.at(cmd, answer, downlink ? 70000 : 20000);
  downlink_hex = kl_com_field(answer, "+RX_H=");
  if (downlink && downlink_hex.length() == 0)
    Serial.println(answer.indexOf("AT_RX_TIMEOUT") >= 0 ? "No downlink" : answer.c_str());
  return ok || downlink_hex.length() > 0;
}

// Frame of this example (7 bytes): IN1 and IN2 raw readings (0..4095), supply voltage raw
// reading, outputs (bit n-1 = OUTn). Decode it in the callback of your backend.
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

  String downlink_hex;
  bool downlink = ask_downlink;
  ask_downlink = (++frames % DOWNLINK_EVERY) == 0;
  if (!sigfox_send(hex, downlink, downlink_hex) || downlink_hex.length() == 0)
    return;

  kl_command_t cmd;
  if (!kl_command_from_hex(downlink_hex.c_str(), cmd)) {
    Serial.printf("Downlink %s: not a command\n", downlink_hex.c_str());
    return;
  }
  Serial.printf("Downlink %s: group %d, param %d, value %g\n", downlink_hex.c_str(), cmd.group,
                cmd.param, cmd.value);
  if (cmd.more)
    ask_downlink = true;                // More commands are waiting: ask in the next frame
  if (set_clock(cmd))
    return;
  uint8_t answer[KL_COMMAND_FRAME_LEN];
  char answer_hex[2 * KL_COMMAND_FRAME_LEN + 1];
  kl_command_answer(cmd, apply(cmd), answer);
  kl_hex_encode(answer, sizeof(answer), answer_hex);
  delay(2000);                          // Short pause between transmissions
  sigfox_send(answer_hex, false, downlink_hex);
}

void setup() {
  Serial.begin(115200);
  board_init();
  kl_com_begin(com);
  com.echo = false;                     // true: print every AT command and answer
  Serial.printf("%s: Sigfox, zone RC%d\n", BOARD_NAME, SIGFOX_ZONE);
  while (!sigfox_setup()) {
    Serial.println("The communication module does not answer");
    delay(5000);
    kl_com_begin(com);
  }
  send_data();
  last_send = millis();
}

void loop() {
  if (millis() - last_send >= SEND_MINUTES * 60000UL) {
    last_send = millis();
    send_data();
  }
}
