#include "digit_app.h"

#include "digit_model.h"
#include "digit_link.h"
#include "bsp_display.h"
#include "bsp_battery.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

#define TAG "digit_app"

typedef enum {
    APP_MENU = 0,
    APP_WAIT,
    APP_PLAY,
} app_state_t;

typedef struct {
    bsp_btn_t btn;
    bsp_btn_ev_t ev;
} input_event_t;

static QueueHandle_t s_input_q;
static digit_state_t s_digit;
static app_state_t s_state;
static digit_role_t s_role;
static uint8_t s_menu_sel;

static lv_obj_t *s_bat;
static lv_obj_t *s_scr;
static lv_obj_t *s_status;
static lv_obj_t *s_digit_label;
static lv_obj_t *s_hint;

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

static void make_bg(lv_obj_t *scr)
{
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x12161f), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
}

static lv_obj_t *make_label(lv_obj_t *scr, int32_t x, int32_t y, int32_t w,
                            int32_t h, lv_color_t color, lv_text_align_t align)
{
    lv_obj_t *l = lv_label_create(scr);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_size(l, w, h);
    lv_obj_set_style_text_color(l, color, 0);
    lv_obj_set_style_text_align(l, align, 0);
    return l;
}

static void show_menu(uint8_t sel)
{
    if (!bsp_lvgl_lock(500)) return;

    s_scr = lv_obj_create(NULL);
    make_bg(s_scr);

    s_bat = make_label(s_scr, 190, 6, 44, 18, lv_color_hex(0x8a94a3),
                       LV_TEXT_ALIGN_RIGHT);
    refresh_battery();

    lv_obj_t *title = make_label(s_scr, 0, 34, 240, 30, lv_color_hex(0xf2f5f7),
                                 LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_label_set_text(title, "DIGIT PICKER");

    lv_color_t host = lv_color_hex(sel == 0 ? 0x4fd1c5 : 0x8a94a3);
    lv_obj_t *h = make_label(s_scr, 24, 110, 192, 32, host, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(h, "1  Host: open hotspot");

    lv_color_t guest = lv_color_hex(sel == 1 ? 0x4fd1c5 : 0x8a94a3);
    lv_obj_t *g = make_label(s_scr, 24, 160, 192, 32, guest, LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(g, "2  Guest: join host");

    s_hint = make_label(s_scr, 0, 272, 240, 20, lv_color_hex(0x8a94a3),
                        LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_hint, "Up/Down select, OK confirm");

    lv_screen_load(s_scr);
    bsp_lvgl_unlock();
}

static void show_wait(const char *text)
{
    if (!bsp_lvgl_lock(500)) return;

    s_scr = lv_obj_create(NULL);
    make_bg(s_scr);

    s_bat = make_label(s_scr, 190, 6, 44, 18, lv_color_hex(0x8a94a3),
                       LV_TEXT_ALIGN_RIGHT);
    refresh_battery();

    lv_obj_t *title = make_label(s_scr, 0, 34, 240, 30, lv_color_hex(0xf2f5f7),
                                 LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_label_set_text(title, "DIGIT PICKER");

    s_status = make_label(s_scr, 12, 150, 216, 30, lv_color_hex(0xffb020),
                          LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_status, text);

    s_hint = make_label(s_scr, 0, 272, 240, 20, lv_color_hex(0x8a94a3),
                        LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_hint, "Long OK: back to menu");

    lv_screen_load(s_scr);
    bsp_lvgl_unlock();
}

static void show_play(void)
{
    if (!bsp_lvgl_lock(500)) return;

    s_scr = lv_obj_create(NULL);
    make_bg(s_scr);

    s_bat = make_label(s_scr, 190, 6, 44, 18, lv_color_hex(0x8a94a3),
                       LV_TEXT_ALIGN_RIGHT);
    refresh_battery();

    lv_obj_t *title = make_label(s_scr, 0, 34, 240, 24, lv_color_hex(0xf2f5f7),
                                 LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_label_set_text(title, "DIGIT PICKER");

    s_status = make_label(s_scr, 0, 70, 240, 20, lv_color_hex(0x4fd1c5),
                           LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_status, "Connected");

    s_digit_label = lv_label_create(s_scr);
    lv_obj_center(s_digit_label);
    lv_obj_set_style_text_color(s_digit_label, lv_color_hex(0x4fd1c5), 0);
    lv_obj_set_style_text_font(s_digit_label, &lv_font_montserrat_48, 0);

    s_hint = make_label(s_scr, 0, 272, 240, 20, lv_color_hex(0x8a94a3),
                        LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(s_hint, "Up +   /   Down -");

    render_digit();
    lv_screen_load(s_scr);
    bsp_lvgl_unlock();
}

static void back_to_menu(void)
{
    digit_link_stop();
    s_state = APP_MENU;
    show_menu(s_menu_sel);
}

static void start_link(void)
{
    esp_err_t err = digit_link_start((uint8_t)s_role);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "link start failed: %s", esp_err_to_name(err));
        show_wait("Wi-Fi start failed, restart");
        s_state = APP_WAIT;
        return;
    }
    s_state = APP_WAIT;
    show_wait("Waiting for peer...");
}

// ---------- 链路事件 ----------

static void handle_link_event(const digit_link_event_t *ev)
{
    switch (ev->kind) {
    case LINK_EV_UP:
        digit_link_send_hello((uint8_t)s_role);
        digit_link_send_digit(digit_value(&s_digit));
        break;
    case LINK_EV_PEER_HELLO:
        digit_link_send_digit(digit_value(&s_digit));
        break;
    case LINK_EV_DIGIT:
        digit_set(&s_digit, ev->value);
        s_state = APP_PLAY;
        show_play();
        break;
    case LINK_EV_LEAVE:
    case LINK_EV_LOST:
        s_state = APP_WAIT;
        show_wait("Connection lost");
        break;
    default:
        break;
    }
}

// ---------- 按键 ----------

static void local_step(int8_t dir)
{
    if (dir > 0) digit_up(&s_digit);
    else if (dir < 0) digit_down(&s_digit);
    digit_link_send_digit(digit_value(&s_digit));
    render_digit();
}

static void handle_input(const input_event_t *in)
{
    if (s_state == APP_MENU) {
        if (in->ev == BSP_BTN_CLICK) {
            if (in->btn == BSP_BTN_UP) {
                s_menu_sel = 0;
                show_menu(s_menu_sel);
            } else if (in->btn == BSP_BTN_DOWN) {
                s_menu_sel = 1;
                show_menu(s_menu_sel);
            } else if (in->btn == BSP_BTN_OK) {
                s_role = (s_menu_sel == 0) ? DIGIT_ROLE_HOST : DIGIT_ROLE_GUEST;
                start_link();
            }
        }
        return;
    }

    // 等待或联机状态下,长按确定键退回菜单并停链路。
    if (in->btn == BSP_BTN_OK && in->ev == BSP_BTN_LONG) {
        digit_link_send_leave();
        back_to_menu();
        return;
    }

    if (s_state != APP_PLAY) return;

    if (in->btn == BSP_BTN_UP && in->ev == BSP_BTN_PRESS) {
        local_step(1);
    } else if (in->btn == BSP_BTN_DOWN && in->ev == BSP_BTN_PRESS) {
        local_step(-1);
    }
}

static void app_task(void *arg)
{
    (void)arg;
    input_event_t in;
    digit_link_event_t lev;

    while (true) {
        while (xQueueReceive(s_input_q, &in, 0) == pdTRUE) {
            handle_input(&in);
        }
        while (digit_link_next_event(&lev)) {
            handle_link_event(&lev);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void digit_app_start(void)
{
    digit_init(&s_digit);
    s_state = APP_MENU;
    s_menu_sel = 0;
    s_role = DIGIT_ROLE_HOST;

    s_input_q = xQueueCreate(8, sizeof(input_event_t));
    if (s_input_q == NULL) {
        ESP_LOGE(TAG, "input queue alloc failed");
        return;
    }

    if (xTaskCreate(app_task, "digit_app", 4096, NULL, 5, NULL) != pdPASS) {
        ESP_LOGE(TAG, "app task create failed");
        return;
    }

    show_menu(s_menu_sel);
}

void digit_app_enqueue_input(bsp_btn_t btn, bsp_btn_ev_t ev)
{
    input_event_t in = { .btn = btn, .ev = ev };
    if (s_input_q != NULL) (void)xQueueSend(s_input_q, &in, 0);
}
