// main/digit_model.h —— 翻数字的纯规则:0 到 9 循环,不依赖硬件,可在电脑上测。
#pragma once

#include <stdint.h>

#define DIGIT_MIN 0
#define DIGIT_MAX 9

typedef struct {
    uint8_t digit;
} digit_state_t;

// 初始化到 0。
void digit_init(digit_state_t *d);

// 上键:数字加 1,到 9 之后回到 0。
void digit_up(digit_state_t *d);

// 下键:数字减 1,到 0 之后回到 9。
void digit_down(digit_state_t *d);

// 直接把数字设成对端发来的值(联机同步,越界时夹到 0..9)。
void digit_set(digit_state_t *d, uint8_t value);

// 当前数字。
uint8_t digit_value(const digit_state_t *d);
