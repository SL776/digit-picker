// Host-only tests for the protocol framing. No ESP-IDF needed.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../main/digit_proto.h"

static void test_hello_roundtrip(void)
{
    uint8_t frame[DIGIT_PROTO_FRAME_MAX];
    uint8_t role = DIGIT_ROLE_GUEST;
    uint8_t flen = digit_proto_encode(DIGIT_MSG_HELLO, &role, 1, frame);
    assert(flen == 5);

    digit_parser_t p;
    digit_parser_init(&p);
    uint8_t type, payload[DIGIT_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;
    for (uint8_t i = 0; i < flen; i++) {
        got = digit_parser_feed(&p, frame[i], &type, payload, &plen);
    }
    assert(got);
    assert(type == DIGIT_MSG_HELLO && plen == 1 && payload[0] == role);
    printf("ok hello roundtrip\n");
}

static void test_digit_roundtrip(void)
{
    uint8_t frame[DIGIT_PROTO_FRAME_MAX];
    uint8_t value = 7;
    uint8_t flen = digit_proto_encode(DIGIT_MSG_DIGIT, &value, 1, frame);
    assert(flen == 5);

    digit_parser_t p;
    digit_parser_init(&p);
    uint8_t type, payload[DIGIT_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;
    for (uint8_t i = 0; i < flen; i++) {
        got = digit_parser_feed(&p, frame[i], &type, payload, &plen);
    }
    assert(got);
    assert(type == DIGIT_MSG_DIGIT && plen == 1 && payload[0] == 7);
    printf("ok digit roundtrip\n");
}

static void test_split_stream_resync(void)
{
    uint8_t frame[DIGIT_PROTO_FRAME_MAX];
    uint8_t value = 3;
    uint8_t flen = digit_proto_encode(DIGIT_MSG_DIGIT, &value, 1, frame);

    digit_parser_t p;
    digit_parser_init(&p);
    uint8_t type, payload[DIGIT_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;

    // 先喂垃圾和错误版本号,解析器应自行重新对齐。
    for (int i = 0; i < 8; i++) {
        digit_parser_feed(&p, 0x00, &type, payload, &plen);
    }
    digit_parser_feed(&p, DIGIT_PROTO_MAGIC, &type, payload, &plen);
    digit_parser_feed(&p, 0x09, &type, payload, &plen); // 错误版本

    for (uint8_t i = 0; i < flen; i++) {
        got = digit_parser_feed(&p, frame[i], &type, payload, &plen);
    }
    assert(got);
    assert(type == DIGIT_MSG_DIGIT && plen == 1 && payload[0] == value);
    printf("ok split stream resync\n");
}

static void test_oversize_length_dropped(void)
{
    digit_parser_t p;
    digit_parser_init(&p);
    uint8_t type, payload[DIGIT_PROTO_PAYLOAD_MAX], plen = 0;
    bool got = false;
    uint8_t bad[4] = { DIGIT_PROTO_MAGIC, DIGIT_PROTO_VERSION, DIGIT_MSG_DIGIT, 12 };
    for (uint8_t i = 0; i < 4; i++) {
        got = digit_parser_feed(&p, bad[i], &type, payload, &plen);
    }
    assert(!got);
    printf("ok oversize dropped\n");
}

int main(void)
{
    test_hello_roundtrip();
    test_digit_roundtrip();
    test_split_stream_resync();
    test_oversize_length_dropped();
    printf("all proto tests passed\n");
    return 0;
}
