// Kontrolog configuration commands, see kontrolog/command.h
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "command.h"

static float scaled_value(int32_t raw, uint8_t subgroup)
{
    return (subgroup == 1) ? raw / 10.0f : (float)raw;
}

bool kl_command_from_frame(const uint8_t *frame, size_t len, kl_command_t &cmd)
{
    if ((frame == NULL) || (len != KL_COMMAND_FRAME_LEN))
        return false;
    cmd.group = frame[0];
    cmd.subgroup = frame[1];
    cmd.param = frame[2];
    cmd.raw = (int32_t)(((uint32_t)frame[3] << 24) | ((uint32_t)frame[4] << 16) |
                        ((uint32_t)frame[5] << 8) | frame[6]);
    cmd.value = scaled_value(cmd.raw, cmd.subgroup);
    cmd.more = (frame[7] == 1);                 // Other values are reserved: no more downlinks
    return true;
}

static int hex_digit(char c)
{
    if ((c >= '0') && (c <= '9')) return c - '0';
    if ((c >= 'a') && (c <= 'f')) return c - 'a' + 10;
    if ((c >= 'A') && (c <= 'F')) return c - 'A' + 10;
    return -1;
}

bool kl_command_from_hex(const char *hex, kl_command_t &cmd)
{
    uint8_t frame[KL_COMMAND_FRAME_LEN];
    size_t digits = 0;
    if (hex == NULL)
        return false;
    for (const char *p = hex; *p; p++) {
        if (isspace((unsigned char)*p))
            continue;
        int d = hex_digit(*p);
        if ((d < 0) || (digits >= 2 * KL_COMMAND_FRAME_LEN))
            return false;                       // Not hex, or longer than 8 bytes
        if (digits % 2 == 0)
            frame[digits / 2] = (uint8_t)(d << 4);
        else
            frame[digits / 2] |= (uint8_t)d;
        digits++;
    }
    if (digits != 2 * KL_COMMAND_FRAME_LEN)
        return false;
    return kl_command_from_frame(frame, KL_COMMAND_FRAME_LEN, cmd);
}

// Unsigned decimal field of up to 5 digits that fits in a byte; advances p
static bool read_field(const char *&p, uint8_t &field)
{
    uint32_t n = 0;
    int digits = 0;
    while (isdigit((unsigned char)*p) && (digits < 5)) {
        n = n * 10 + (*p++ - '0');
        digits++;
    }
    if ((digits == 0) || isdigit((unsigned char)*p) || (n > 255))
        return false;
    field = (uint8_t)n;
    return true;
}

bool kl_command_from_text(const char *text, kl_command_t &cmd)
{
    if (text == NULL)
        return false;
    const char *p = text;
    for (int i = 0; (i < 10) && *p && !isdigit((unsigned char)*p); i++)
        p++;                                    // Skip a prefix such as "CMD " (up to 10 characters)

    kl_command_t c = {};
    if (!read_field(p, c.group) || (*p++ != '_') || !read_field(p, c.param))
        return false;
    if (*p == '_') {
        p++;
        if (!read_field(p, c.subgroup))
            return false;
    }
    if (*p++ != '=')
        return false;

    char value[16];                             // Up to 15 characters, as the firmware
    size_t n = 0;
    while (*p && (*p != '&') && (*p != '\r') && (*p != '\n') && (n < sizeof(value) - 1))
        value[n++] = *p++;
    value[n] = 0;
    char *end;
    double v = strtod(value, &end);
    while (isspace((unsigned char)*end))
        end++;
    if ((n == 0) || (*end != 0))
        return false;                           // Empty or not a number

    c.value = (float)v;
    c.raw = (int32_t)lround((c.subgroup == 1) ? v * 10.0 : v);
    c.more = false;
    cmd = c;
    return true;
}

void kl_command_to_frame(const kl_command_t &cmd, uint8_t frame[KL_COMMAND_FRAME_LEN])
{
    uint32_t v = (uint32_t)cmd.raw;
    frame[0] = cmd.group;
    frame[1] = cmd.subgroup;
    frame[2] = cmd.param;
    frame[3] = (uint8_t)(v >> 24);
    frame[4] = (uint8_t)(v >> 16);
    frame[5] = (uint8_t)(v >> 8);
    frame[6] = (uint8_t)v;
    frame[7] = cmd.more ? 1 : 0;
}

void kl_command_answer(const kl_command_t &cmd, bool accepted, uint8_t answer[KL_COMMAND_FRAME_LEN])
{
    memset(answer, 0, KL_COMMAND_FRAME_LEN);
    if (!accepted) {
        answer[0] = KL_ANSWER_REJECTED;
        return;
    }
    uint32_t v = (uint32_t)cmd.raw;
    answer[0] = KL_ANSWER_ACCEPTED;
    answer[1] = cmd.group;
    answer[2] = cmd.subgroup;
    answer[3] = cmd.param;
    answer[4] = (uint8_t)(v >> 24);
    answer[5] = (uint8_t)(v >> 16);
    answer[6] = (uint8_t)(v >> 8);
    answer[7] = (uint8_t)v;
}

void kl_hex_encode(const uint8_t *data, size_t len, char *out)
{
    static const char HEX_DIGITS[] = "0123456789ABCDEF";
    for (size_t i = 0; i < len; i++) {
        *out++ = HEX_DIGITS[data[i] >> 4];
        *out++ = HEX_DIGITS[data[i] & 0x0F];
    }
    *out = 0;
}
