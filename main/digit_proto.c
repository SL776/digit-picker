#include "digit_proto.h"

#include <stddef.h>

enum {
    PS_WAIT_MAGIC = 0,
    PS_WAIT_VERSION,
    PS_WAIT_TYPE,
    PS_WAIT_LEN,
    PS_PAYLOAD,
};

uint8_t digit_proto_encode(uint8_t type, const uint8_t *payload, uint8_t len,
                           uint8_t *out)
{
    if (out == NULL || len > DIGIT_PROTO_PAYLOAD_MAX) return 0;
    if (len > 0 && payload == NULL) return 0;

    out[0] = DIGIT_PROTO_MAGIC;
    out[1] = DIGIT_PROTO_VERSION;
    out[2] = type;
    out[3] = len;
    for (uint8_t i = 0; i < len; i++) out[4 + i] = payload[i];
    return (uint8_t)(4u + len);
}

void digit_parser_init(digit_parser_t *p)
{
    p->state = PS_WAIT_MAGIC;
    p->len = 0;
    p->type = 0;
    p->payload_len = 0;
}

bool digit_parser_feed(digit_parser_t *p, uint8_t byte, uint8_t *type,
                       uint8_t *payload, uint8_t *payload_len)
{
    switch (p->state) {
    case PS_WAIT_MAGIC:
        if (byte == DIGIT_PROTO_MAGIC) p->state = PS_WAIT_VERSION;
        return false;
    case PS_WAIT_VERSION:
        if (byte == DIGIT_PROTO_VERSION) {
            p->state = PS_WAIT_TYPE;
        } else {
            p->state = PS_WAIT_MAGIC;
        }
        return false;
    case PS_WAIT_TYPE:
        p->type = byte;
        p->state = PS_WAIT_LEN;
        return false;
    case PS_WAIT_LEN:
        if (byte > DIGIT_PROTO_PAYLOAD_MAX) {
            p->state = PS_WAIT_MAGIC;
            return false;
        }
        p->payload_len = byte;
        p->len = 0;
        if (byte == 0) {
            p->state = PS_WAIT_MAGIC;
            *type = p->type;
            *payload_len = 0;
            return true;
        }
        p->state = PS_PAYLOAD;
        return false;
    case PS_PAYLOAD:
        p->buf[p->len++] = byte;
        if (p->len < p->payload_len) return false;
        p->state = PS_WAIT_MAGIC;
        *type = p->type;
        *payload_len = p->payload_len;
        for (uint8_t i = 0; i < p->payload_len; i++) payload[i] = p->buf[i];
        return true;
    default:
        p->state = PS_WAIT_MAGIC;
        return false;
    }
}
