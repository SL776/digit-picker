#include "digit_app.h"

#include "digit_model.h"
#include "bsp_display.h"
#include "bsp_battery.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lvgl.h"
#include <stdio.h>

#define TAG "digit_app"

typedef struct {
    bsp_btn_t btn;
    bsp_btn_ev_t ev;
} input_event_t;

static QueueHandle_t s_input_q;
static digit_state_t s_digit;

static lv_obj_t *s_bat;
static lv_obj_t *s_digit_label;

static void refresh_battery(void)
{
    if (s_bat == NULL) return;
    int soc = bsp_battery_soc();
    char buf[16];
    if (soc < 0) {
        snprintf(buf, sizeof(buf), "--");
    } else {
        snprintf(buf, sizeof(buf), "%d%%", soc);
    }
    lv_label_set_text(s_bat, buf);
}

static void render_digit(void)
{
    if (s_digit_label == NULL) return;
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", digit_value(&s_digit));
    lv_label_set_text(s_digit_label, buf);
}

static void handle_input(const input_event_t *in)
{
    if (in->ev != BSP_BTN_PRESS) return;

    bool changed = false;
    if (in->btn == BSP_BTN_UP) {
        digit_up(&s_digit);
        changed = true;
    } else if (in->btn == BSP_BTN_DOWN) {
        digit_down(&s_digit);
        changed = true;
    }
    // 确定键在本应用里不做任何动作。

    if (!changed) return;

    if (bsp_lvgl_lock(200)) {
        render_digit();
        bsp_lvgl_unlock();
    }
}

static void app_task(void *arg)
{
    (void)arg;
    input_event_t in;
    while (true) {
        if (xQueueReceive(s_input_q, &in, pdMS_TO_TICKS(100)) == pdTRUE) {
            handle_input(&in);
        }
    }
}

static void build_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x12161f), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    s_bat = lv_label_create(scr);
    lv_obj_set_pos(s_bat, 190, 6);
    lv_obj_set_size(s_bat, 44, 18);
    lv_obj_set_style_text_color(s_bat, lv_color_hex(0x8a94a3), 0);
    lv_obj_set_style_text_align(s_bat, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_text(s_bat, "--");

    lv_obj_t *title = lv_label_create(scr);
    lv_obj_set_pos(title, 0, 40);
    lv_obj_set_size(title, 240, 24);
    lv_obj_set_style_text_color(title, lv_color_hex(0xf2f5f7), 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_label_set_text(title, "DIGIT PICKER");

    s_digit_label = lv_label_create(scr);
    lv_obj_center(s_digit_label);
    lv_obj_set_style_text_color(s_digit_label, lv_color_hex(0x4fd1c5), 0);
    lv_obj_set_style_text_font(s_digit_label, &lv_font_montserrat_48, 0);

    lv_obj_t *hint = lv_label_create(scr);
    lv_obj_set_pos(hint, 0, 272);
    lv_obj_set_size(hint, 240, 20);
    lv_obj_set_style_text_color(hint, lv_color_hex(0x8a94a3), 0);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(hint, "Up +   /   Down -");

    lv_screen_load(scr);

    refresh_battery();
    render_digit();
}

void digit_app_start(void)
{
    digit_init(&s_digit);

    s_input_q = xQueueCreate(8, sizeof(input_event_t));
    if (s_input_q == NULL) {
        ESP_LOGE(TAG, "input queue alloc failed");
        return;
    }

    if (xTaskCreate(app_task, "digit_app", 4096, NULL, 5, NULL) != pdPASS) {
        ESP_LOGE(TAG, "app task create failed");
        return;
    }

    if (bsp_lvgl_lock(500)) {
        build_screen();
        bsp_lvgl_unlock();
    }
}

void digit_app_enqueue_input(bsp_btn_t btn, bsp_btn_ev_t ev)
{
    input_event_t in = { .btn = btn, .ev = ev };
    if (s_input_q != NULL) (void)xQueueSend(s_input_q, &in, 0);
}
