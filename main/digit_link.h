// main/digit_link.h —— 两台 AI Passport 直连的 Wi-Fi / TCP 链路。
//
// 拓扑(同一屋内):主机开开放热点并监听 TCP,客人作为 STA 连上后直连主机地址。
// 不需要路由器,也不需要公网服务器。
//
// 线程模型:链路任务只负责收发字节,把解析后的事件塞进队列;应用任务取走事件,
// 串行改写状态。
#pragma once

#include "digit_proto.h"
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    LINK_EV_NONE = 0,
    LINK_EV_UP,          // 通道已建立,可以互发招呼
    LINK_EV_PEER_HELLO, // 收到对端招呼
    LINK_EV_DIGIT,      // 对端发来的当前数字
    LINK_EV_LEAVE,      // 对端主动离开
    LINK_EV_LOST,       // 连接断开或重连失败
} digit_link_ev_kind_t;

typedef struct {
    uint8_t kind;
    uint8_t peer_role; // PEER_HELLO 时生效
    uint8_t value;     // DIGIT 时生效
} digit_link_event_t;

// 启动链路。重复调用返回 ESP_ERR_INVALID_STATE。
esp_err_t digit_link_start(uint8_t role);

// 停链路、关套接字并释放 Wi-Fi。可重复调用。
esp_err_t digit_link_stop(void);

// 取一个应用事件;队列空时返回 false。
bool digit_link_next_event(digit_link_event_t *out);

void digit_link_send_hello(uint8_t role);
void digit_link_send_digit(uint8_t value);
void digit_link_send_leave(void);
