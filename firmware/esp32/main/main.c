/*
 * Waits for "DONE <id>" from the STM32, sends a phone notification, and answers
 * "OK <id>" or "FAIL <id>". The STM32 decides when to try again.
 */
#include <inttypes.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "link_protocol.h"
#include "ntfy.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "wifi.h"

#define LINK_UART      UART_NUM_2 /* UART0 is the USB console */
#define LINK_BAUD      115200
#define LINK_RX_BUFFER 256
#define LINK_WAIT_MS   50

#define TEST_BUTTON GPIO_NUM_0 /* The BOOT button. Pressed is low */

static const char *TAG = "laundry";

static uint32_t now_ms(void) {
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void start_nvs(void) {
    /* Wi-Fi keeps its calibration here. Nothing of ours is lost by erasing it. */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

static void start_link(void) {
    const uart_config_t config = {
        .baud_rate = LINK_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(LINK_UART, LINK_RX_BUFFER, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(LINK_UART, &config));
    ESP_ERROR_CHECK(uart_set_pin(LINK_UART, CONFIG_LAUNDRY_LINK_TX_GPIO,
                                 CONFIG_LAUNDRY_LINK_RX_GPIO, UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE));
    /* So a loose wire, or an STM32 that is off, looks like silence. */
    ESP_ERROR_CHECK(gpio_pullup_en(CONFIG_LAUNDRY_LINK_RX_GPIO));
}

static void start_button(void) {
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << TEST_BUTTON,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
}

static bool send_alert(const char *title, const char *message) {
    if (!wifi_connected()) {
        ESP_LOGW(TAG, "can't send an alert: no Wi-Fi");
        return false;
    }
    return ntfy_send(title, message);
}

static void handle_done(link_protocol *protocol, uint32_t id) {
    bool sent = link_protocol_is_repeat(protocol, id, now_ms());
    if (sent) {
        ESP_LOGI(TAG, "load %" PRIu32 " was already sent, not sending it again", id);
    } else {
        ESP_LOGI(TAG, "load %" PRIu32 " is done", id);
        sent = send_alert("Laundry is done", "The washer has finished.");
        if (sent) {
            link_protocol_sent(protocol, id, now_ms());
        }
    }

    char reply[24];
    const int length = snprintf(reply, sizeof reply, "%s %" PRIu32 "\n", sent ? "OK" : "FAIL", id);
    uart_write_bytes(LINK_UART, reply, (size_t)length);
}

void app_main(void) {
    if (sizeof CONFIG_LAUNDRY_WIFI_SSID == 1U || sizeof CONFIG_LAUNDRY_NTFY_TOPIC == 1U) {
        ESP_LOGE(TAG, "set the Wi-Fi name and ntfy topic with idf.py menuconfig");
        return;
    }

    static link_protocol protocol;
    link_protocol_init(&protocol);
    start_nvs();
    start_link();
    start_button();
    wifi_start();

    bool was_pressed = true; /* Must be released once before it counts */
    while (true) {
        /* Waits up to LINK_WAIT_MS, which also debounces the button. */
        uint8_t byte;
        if (uart_read_bytes(LINK_UART, &byte, 1, pdMS_TO_TICKS(LINK_WAIT_MS)) == 1) {
            uint32_t id;
            if (link_protocol_receive(&protocol, (char)byte, &id)) {
                handle_done(&protocol, id);
            }
            continue;
        }

        const bool pressed = gpio_get_level(TEST_BUTTON) == 0;
        if (pressed && !was_pressed) {
            send_alert("Laundry detector test", "Phone alerts are working.");
        }
        was_pressed = pressed;
    }
}
