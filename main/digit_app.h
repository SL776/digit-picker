// main/digit_app.h —— 翻数字应用:串起模型、按键、链路和界面。
#pragma once

#include "bsp_button.h"

void digit_app_start(void);

// 由 main.c 的按键回调调用,把按键事件放进应用队列。
void digit_app_enqueue_input(bsp_btn_t btn, bsp_btn_ev_t ev);
