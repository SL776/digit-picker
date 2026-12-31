// main/digit_proto.h —— 联机报文编解码(纯 C,可宿主测试)。
//
// 链路是 TCP 可靠流,本身保证有序和重传,应用层只做定长帧拆分和版本校验。
// 帧格式(小端无关):
//   [0] 0x50 魔数   [1] 协议版本   [2] 类型   [3] 负载长度   [4..] 负载
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define DIGIT_PROTO_MAGIC       0x50u
#define DIGIT_PROTO_VERSION     1u
#define DIGIT_PROTO_PAYLOAD_MAX 1u
#define DIGIT_PROTO_FRAME_MAX  (4u + DIGIT_PROTO_PAYLOAD_MAX)

typedef enum {
    DIGIT_ROLE_HOST = 0,
    DIGIT_ROLE_GUEST,
} digit_role_t;

typedef enum {
    DIGIT_MSG_HELLO = 1,  // 负载 [role]
    DIGIT_MSG_DIGIT = 2,  // 负载 [0..9]
    DIGIT_MSG_LEAVE = 3,  // 无负载
} digit_msg_type_t;

// 编码一帧。out 至少 DIGIT_PROTO_FRAME_MAX 字节;返回帧长,0 表示参数非法。
uint8_t digit_proto_encode(uint8_t type, const uint8_t *payload, uint8_t len,
                           uint8_t *out);

// 逐字节喂入的帧解析器。吐出完整一帧时返回 true。
typedef struct {
    uint8_t buf[DIGIT_PROTO_FRAME_MAX];
    uint8_t len;
    uint8_t state;
    uint8_t type;
    uint8_t payload_len;
} digit_parser_t;

void digit_parser_init(digit_parser_t *p);
bool digit_parser_feed(digit_parser_t *p, uint8_t byte, uint8_t *type,
                       uint8_t *payload, uint8_t *payload_len);
