// Buttons and taps -> ui_page_step (see input.h).
//
// Buttons are polled every POLL_MS and count on the press, after DEBOUNCE samples in a
// row read pressed. The touch controller pulses its interrupt line low for every report
// while a finger is down (many a second), so an edge counts as a tap only after
// TAP_QUIET_MS without one: one touch, however long, is one step.
#include "input.h"
#include "board.h"
#include "display.h"
#include "spark_data.h"
#include "ui.h"

#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define POLL_MS       20
#define DEBOUNCE      2
#define TAP_QUIET_MS  350

static const char *TAG = "input";
static volatile unsigned s_next, s_prev, s_edges, s_taps;
static volatile uint32_t s_last_edge_ms;
static volatile bool     s_tap_pending;

input_counts_t input_counts(void)
{
    return (input_counts_t){ .next = s_next, .prev = s_prev, .touch_edges = s_edges, .taps = s_taps };
}

#if defined(BOARD_TOUCH_INT_GPIO)
static void IRAM_ATTR touch_isr(void *arg)
{
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    s_edges++;
    if (now - s_last_edge_ms > TAP_QUIET_MS) s_tap_pending = true;
    s_last_edge_ms = now;
}
#endif

static void step(int d)
{
    if (display_lock(500) == ESP_OK) {
        ui_page_step(d);
        display_unlock();
    }
}

typedef struct { int gpio; int run; bool down; } btn_t;

static bool poll_btn(btn_t *b)          // true on a debounced press
{
    if (b->gpio < 0) return false;
    bool level_down = gpio_get_level(b->gpio) == 0;
    b->run = level_down ? b->run + 1 : 0;
    if (!b->down && b->run >= DEBOUNCE) { b->down = true; return true; }
    if (b->down && !level_down) b->down = false;
    return false;
}

static void input_task(void *arg)
{
#ifdef BOARD_BTN_NEXT_GPIO
    btn_t next = { .gpio = BOARD_BTN_NEXT_GPIO };
#else
    btn_t next = { .gpio = -1 };
#endif
#ifdef BOARD_BTN_PREV_GPIO
    btn_t prev = { .gpio = BOARD_BTN_PREV_GPIO };
#else
    btn_t prev = { .gpio = -1 };
#endif
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
        if (poll_btn(&next)) { s_next++; step(+1); }
        if (poll_btn(&prev)) { s_prev++; step(-1); }
        if (s_tap_pending) {
            s_tap_pending = false;
            s_taps++;
            step(+1);
        }
    }
}

static void input_pin(int gpio)
{
    gpio_config_t c = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&c));
}

void input_start(void)
{
#if defined(BOARD_BTN_NEXT_GPIO) || defined(BOARD_BTN_PREV_GPIO) || defined(BOARD_TOUCH_INT_GPIO)
#ifdef BOARD_BTN_NEXT_GPIO
    input_pin(BOARD_BTN_NEXT_GPIO);
#endif
#ifdef BOARD_BTN_PREV_GPIO
    input_pin(BOARD_BTN_PREV_GPIO);
#endif
#ifdef BOARD_TOUCH_INT_GPIO
    input_pin(BOARD_TOUCH_INT_GPIO);
    gpio_set_intr_type(BOARD_TOUCH_INT_GPIO, GPIO_INTR_NEGEDGE);
    esp_err_t err = gpio_install_isr_service(0);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {   // INVALID_STATE: someone installed it already
        ESP_LOGW(TAG, "no touch: isr service %s", esp_err_to_name(err));
    } else {
        gpio_isr_handler_add(BOARD_TOUCH_INT_GPIO, touch_isr, NULL);
    }
#endif
    xTaskCreatePinnedToCore(input_task, "input", 3072, NULL, 4, NULL, 0);
    ESP_LOGI(TAG, "buttons and touch page through the screens");
#else
    (void)input_pin;
#endif
}
