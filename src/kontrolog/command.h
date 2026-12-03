// Kontrolog configuration commands: the 8-byte downlink frame of Sigfox, LoRaWAN and the Ubidots
// functions, the text commands of the display / serial port, and the answer frame.
// Same format as the Kontrolog firmware (docs/protocol_spec.md). Board independent.
//
// Downlink frame (8 bytes):   GG SS PP VV VV VV VV NN
//   GG group (1-5 = IN1-IN5, 12 = OUT1 ...), SS subgroup = scale of the value (01 = value x10,
//   one decimal), PP parameter, VVVVVVVV value (int32, big-endian, two's complement),
//   NN 1 = another downlink follows.
// Text command:               <group>_<param>[_<subgroup>]=<value>      e.g. 12_1=1, 1_5=1.5
// Answer (uplink, 8 bytes):   F0 GG SS PP VV VV VV VV  accepted (value as received)
//                             FE 00 00 00 00 00 00 00  rejected
#ifndef kontrolog_command_h
#define kontrolog_command_h

#include <stddef.h>
#include <stdint.h>

#define KL_COMMAND_FRAME_LEN  8
#define KL_ANSWER_ACCEPTED    0xF0
#define KL_ANSWER_REJECTED    0xFE

struct kl_command_t {
    uint8_t group;
    uint8_t subgroup;           // Scale: 1 = the frame value is x10
    uint8_t param;
    int32_t raw;                // Value of the frame, as received (x10 when subgroup = 1)
    float   value;              // Value in engineering units (raw / 10 when subgroup = 1)
    bool    more;               // Another downlink follows: ask for it again
};

// 8-byte frame -> command. False when len is not 8.
bool kl_command_from_frame(const uint8_t *frame, size_t len, kl_command_t &cmd);

// Frame as hex text (16 hex digits, spaces allowed, e.g. "0C0001000000010000" or the
// "downlinkData" of the Ubidots downlink function) -> command. False when it is not valid hex
// of 8 bytes.
bool kl_command_from_hex(const char *hex, kl_command_t &cmd);

// Text command "<group>_<param>[_<subgroup>]=<value>" -> command. Up to 10 leading non-digit
// characters are skipped; the value ends at the end of the text, '&', '\r' or '\n'.
// The value keeps its decimals; raw is the value of the equivalent frame. False when not valid.
bool kl_command_from_text(const char *text, kl_command_t &cmd);

// Command -> 8-byte frame (e.g. to send it to another Kontrolog)
void kl_command_to_frame(const kl_command_t &cmd, uint8_t frame[KL_COMMAND_FRAME_LEN]);

// Answer frame: F0 + group, subgroup, param and raw value when accepted; FE + zeros when rejected
void kl_command_answer(const kl_command_t &cmd, bool accepted, uint8_t answer[KL_COMMAND_FRAME_LEN]);

// Bytes -> upper case hex text; out must hold 2 * len + 1 characters
void kl_hex_encode(const uint8_t *data, size_t len, char *out);

#endif
