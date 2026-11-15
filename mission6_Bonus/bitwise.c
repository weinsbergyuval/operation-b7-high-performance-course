#include "bitwise.h"

#include <string.h>

/* A - value of one digit character, or -1 if it isn't a legal digit in this base. */
static int digit_value(char c, unsigned base)
{
    int value;

    if (c >= '0' && c <= '9')
        value = c - '0';
    else if (c >= 'A' && c <= 'F')
        value = c - 'A' + 10;
    else if (c >= 'a' && c <= 'f')
        value = c - 'a' + 10;
    else
        return -1;

    /* A - '7' is not a binary digit, and 'A' is not a decimal digit. */
    if ((unsigned)value >= base)
        return -1;
    return value;
}

int parse_base_number(const char *text, unsigned base, uint32_t *out)
{
    uint32_t result = 0;
    size_t i = 0;

    if (text == NULL || out == NULL)
        return 0;
    if (base != 2 && base != 10 && base != 16)
        return 0;

    /* A - skip an optional "0b"/"0B" (base 2) or "0x"/"0X" (base 16) prefix. */
    if (text[0] == '0' &&
        ((base == 2 && (text[1] == 'b' || text[1] == 'B')) ||
         (base == 16 && (text[1] == 'x' || text[1] == 'X'))))
        i = 2;

    /* A - the prefix is not a number: at least one digit must follow. */
    if (text[i] == '\0')
        return 0;

    for (; text[i] != '\0'; i++) {
        int digit = digit_value(text[i], base);

        /* A - signs, spaces and wrong letters are all rejected here. */
        if (digit < 0)
            return 0;
        /* A - result * base + digit must stay <= UINT32_MAX; check before computing it. */
        if (result > (UINT32_MAX - (uint32_t)digit) / base)
            return 0;
        result = result * base + (uint32_t)digit;
    }

    /* A - write the answer only on success. */
    *out = result;
    return 1;
}

int format_binary(uint32_t value, unsigned width, char *out, size_t capacity)
{
    unsigned i;

    /* A - on failure leave an empty string, if it is safe to write. */
    if (out != NULL && capacity > 0)
        out[0] = '\0';

    if (out == NULL || width < 1 || width > 32)
        return 0;
    /* A - need width digits plus '\0'. */
    if ((size_t)width + 1 > capacity)
        return 0;
    /* A - every 1-bit must fit in width bits (no cutting off bits).
       Shifting a 32-bit value by 32 is undefined, so only check when width < 32. */
    if (width < 32 && (value >> width) != 0)
        return 0;

    /* A - most significant bit first: position 0 holds bit (width - 1). */
    for (i = 0; i < width; i++) {
        unsigned bit = (value >> (width - 1 - i)) & 1u;

        out[i] = bit ? '1' : '0';
    }
    out[width] = '\0';
    return 1;
}

int decode_twos_complement(uint32_t raw, unsigned bits, int32_t *out)
{
    uint32_t sign_bit;

    if (out == NULL || bits < 2 || bits > 16)
        return 0;
    /* A - raw may not have any 1-bits above the given width. */
    if ((raw >> bits) != 0)
        return 0;

    sign_bit = 1u << (bits - 1);
    if (raw & sign_bit)
        /* A - top bit set -> negative: value = raw - 2^bits, computed in int32_t (no overflow). */
        *out = (int32_t)raw - (int32_t)(1u << bits);
    else
        *out = (int32_t)raw;
    return 1;
}

int encode_twos_complement(int32_t value, unsigned bits, uint32_t *out)
{
    int32_t min;
    int32_t max;

    if (out == NULL || bits < 2 || bits > 16)
        return 0;

    /* A - range of a signed number with this many bits, e.g. 8 bits -> -128..127. */
    min = -(int32_t)(1u << (bits - 1));
    max = (int32_t)(1u << (bits - 1)) - 1;
    if (value < min || value > max)
        return 0;

    if (value >= 0)
        *out = (uint32_t)value;
    else
        /* A - negative -> value + 2^bits, which is already a positive number in range. */
        *out = (uint32_t)(value + (int32_t)(1u << bits));
    return 1;
}

int unpack_packet(uint16_t word, PacketFields *out)
{
    if (out == NULL)
        return 0;
    /* A - bits 15-12 = type, 11-8 = index, 7-0 = payload: shift down, then mask. */
    out->type = (uint8_t)((word >> 12) & 0x0Fu);
    out->index = (uint8_t)((word >> 8) & 0x0Fu);
    out->payload = (uint8_t)(word & 0xFFu);
    return 1;
}

int pack_packet(const PacketFields *fields, uint16_t *out)
{
    if (fields == NULL || out == NULL)
        return 0;
    /* A - type and index only have 4 bits each. */
    if (fields->type > 15 || fields->index > 15)
        return 0;
    /* A - shift each field to its place and join them with OR. */
    *out = (uint16_t)(((unsigned)fields->type << 12) |
                      ((unsigned)fields->index << 8) |
                      (unsigned)fields->payload);
    return 1;
}

int decode_channel(const PacketFields *packets, size_t count,
                   uint8_t type, uint8_t key,
                   char *out, size_t capacity)
{
    uint8_t chars[16];
    int seen[16] = {0};
    size_t length = 0;
    size_t i;

    /* A - on failure leave an empty string, if it is safe to write. */
    if (out != NULL && capacity > 0)
        out[0] = '\0';
    if (out == NULL || (packets == NULL && count > 0))
        return 0;

    /* A - collect only this channel's packets, placed by their index (order in the array doesn't matter). */
    for (i = 0; i < count; i++) {
        unsigned index = packets[i].index;

        if (packets[i].type != type)
            continue;
        /* A - at most 16 positions (0-15), and no position twice. */
        if (index > 15 || seen[index])
            return 0;
        seen[index] = 1;
        chars[index] = (uint8_t)(packets[i].payload ^ key);
        if (index + 1 > length)
            length = index + 1;
    }

    /* A - need at least one character plus the '\0'. */
    if (length < 2)
        return 0;
    for (i = 0; i < length; i++) {
        /* A - no holes in 0..length-1. */
        if (!seen[i])
            return 0;
        if (i == length - 1) {
            /* A - the last index must be the single '\0'. */
            if (chars[i] != 0)
                return 0;
        } else if (chars[i] < 0x20 || chars[i] > 0x7E) {
            /* A - everything before it must be printable ASCII (this also rejects an early '\0'). */
            return 0;
        }
    }

    /* A - room for the whole message including '\0'. */
    if (length > capacity)
        return 0;
    for (i = 0; i < length; i++)
        out[i] = (char)chars[i];
    return 1;
}

/* A - build a 16-bit number from two bytes stored Little-Endian (low byte first). */
static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)((unsigned)bytes[0] | ((unsigned)bytes[1] << 8));
}

int parse_meeting_record(const uint8_t raw[10], MeetingRecord *out)
{
    uint8_t checksum = 0;
    int32_t adjust;
    int32_t final_minute;
    MeetingRecord record;
    size_t i;

    /* A - on failure out must be zeroed, so clear it first. */
    if (out != NULL)
        memset(out, 0, sizeof(*out));
    if (raw == NULL || out == NULL)
        return 0;

    /* A - checksum = XOR of bytes 0-8, must equal byte 9. */
    for (i = 0; i < 9; i++)
        checksum = (uint8_t)(checksum ^ raw[i]);
    if (checksum != raw[9])
        return 0;

    record.meeting_id = read_le16(&raw[0]);
    record.base_minute = read_le16(&raw[2]);
    record.location_code = read_le16(&raw[4]);
    record.flags = raw[6];

    if (record.meeting_id == 0 || record.location_code == 0 ||
        record.base_minute > 1439)
        return 0;
    /* A - only bit 0 (confirmed) and bit 1 (cancelled) may be used, and not both together. */
    if ((record.flags & ~0x03u) != 0 || record.flags == 0x03)
        return 0;
    /* A - reserved byte must be zero. */
    if (raw[7] != 0)
        return 0;

    /* A - byte 8 is a signed 8-bit two's-complement minute correction. */
    if (!decode_twos_complement(raw[8], 8, &adjust))
        return 0;
    final_minute = (int32_t)record.base_minute + adjust;
    /* A - real time must be within one day (00:00-23:59). */
    if (final_minute < 0 || final_minute > 1439)
        return 0;

    record.minute_adjust = (int16_t)adjust;
    record.final_minute = (uint16_t)final_minute;
    /* A - write the result only for a valid record. */
    *out = record;
    return 1;
}

int find_confirmed_meeting(FILE *input, MeetingRecord *out)
{
    MeetingRecord found;
    MeetingRecord current;
    uint8_t raw[10];
    size_t active = 0;

    /* A - on failure out must be zeroed. */
    if (out != NULL)
        memset(out, 0, sizeof(*out));
    if (input == NULL || out == NULL)
        return 0;
    memset(&found, 0, sizeof(found));

    for (;;) {
        /* A - read raw bytes, never straight into a struct (padding/byte order). */
        size_t n = fread(raw, 1, sizeof(raw), input);

        if (n == 0)
            break;
        /* A - a partial record means the file was cut in the middle. */
        if (n != sizeof(raw))
            return 0;
        /* A - skip broken records. */
        if (!parse_meeting_record(raw, &current))
            continue;
        /* A - active = confirmed bit on and cancelled bit off. */
        if ((current.flags & 0x01u) && !(current.flags & 0x02u)) {
            active++;
            found = current;
        }
    }
    /* A - fread returned 0: make sure it was a normal end of file, not a read error. */
    if (ferror(input))
        return 0;
    /* A - exactly one active meeting, not zero and not two. */
    if (active != 1)
        return 0;
    *out = found;
    return 1;
}

/* A - true if c is one hexadecimal digit (0-9, A-F, a-f). */
static int is_hex_digit(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') ||
           (c >= 'a' && c <= 'f');
}

int resolve_location(const PacketFields *packets, size_t count,
                     uint8_t key, uint16_t location_code,
                     char *out, size_t capacity)
{
    char message[16];
    char code_text[5];
    const char *place;
    uint32_t code;
    size_t place_length;
    size_t i;

    /* A - on failure leave an empty string, if it is safe to write. */
    if (out != NULL && capacity > 0)
        out[0] = '\0';
    if (out == NULL)
        return 0;

    /* A - channel 0xE holds "LOC:HHHH=PLACE". */
    if (!decode_channel(packets, count, 0x0E, key, message, sizeof(message)))
        return 0;

    if (strncmp(message, "LOC:", 4) != 0)
        return 0;
    /* A - exactly four hex digits, then '='. */
    for (i = 4; i < 8; i++) {
        if (!is_hex_digit(message[i]))
            return 0;
    }
    if (message[8] != '=')
        return 0;

    /* A - copy just the 4 digits so parse_base_number reads them alone. */
    memcpy(code_text, &message[4], 4);
    code_text[4] = '\0';
    if (!parse_base_number(code_text, 16, &code))
        return 0;
    /* A - the code from the message must match the code from the meeting archive. */
    if (code != location_code)
        return 0;

    /* A - PLACE: not empty, only capital Latin letters. */
    place = &message[9];
    place_length = strlen(place);
    if (place_length == 0)
        return 0;
    for (i = 0; i < place_length; i++) {
        if (place[i] < 'A' || place[i] > 'Z')
            return 0;
    }

    /* A - room for the name and its '\0'. */
    if (place_length + 1 > capacity)
        return 0;
    memcpy(out, place, place_length + 1);
    return 1;
}
