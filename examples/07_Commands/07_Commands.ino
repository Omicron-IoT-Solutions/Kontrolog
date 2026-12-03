// Kontrolog BSP example 07: Kontrolog configuration commands from the serial monitor.
// Type a text command or a downlink frame in hex (as sent by Sigfox, LoRaWAN or the Ubidots
// downlink function) and press Enter:
//   12_1=1                 OUT1 on   (group 12 = OUT1, 13 = OUT2 ...; param 1 = state)
//   0D00010000000100       OUT2 on, as a downlink frame: GG SS PP VVVVVVVV NN
//   1_5_1=1.5              any other command is decoded, then rejected
// The sketch answers with the frame the Kontrolog sends back: F0... accepted, FE... rejected.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX (OUT1..OUT5 = groups 12..16).
#include <KontrologMini.h>

const uint8_t OUTPUT_GROUP_FIRST = 12;  // Group of OUT1 (standard map of the Kontrolog protocol)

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

void setup() {
  Serial.begin(115200);
  board_init();
  Serial.printf("%s: type a command, e.g. 12_1=1 or 0C00010000000100\n", BOARD_NAME);
}

void loop() {
  if (!Serial.available())
    return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0)
    return;

  kl_command_t cmd;
  bool valid = kl_command_from_text(line.c_str(), cmd) || kl_command_from_hex(line.c_str(), cmd);
  if (!valid) {
    Serial.printf("'%s': not a command\n", line.c_str());
    return;
  }
  Serial.printf("group %d, subgroup %d, param %d, value %g (raw %ld)%s\n", cmd.group, cmd.subgroup,
                cmd.param, cmd.value, (long)cmd.raw, cmd.more ? ", more follow" : "");

  uint8_t answer[KL_COMMAND_FRAME_LEN];
  char hex[2 * KL_COMMAND_FRAME_LEN + 1];
  kl_command_answer(cmd, apply(cmd), answer);
  kl_hex_encode(answer, sizeof(answer), hex);
  Serial.printf("answer %s\n", hex);
}
