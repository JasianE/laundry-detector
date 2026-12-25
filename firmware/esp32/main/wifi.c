#include "wifi.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "sdkconfig.h"

#define RETRY_US (5 * 1000 * 1000)

static const char *TAG = "wifi";

static atomic_bool connected;
static esp_timer_handle_t retry_timer;

static void retry(void *arg) {
    esp_wifi_connect();
}

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *event = data;
        connected = false;
        ESP_LOGW(TAG, "not connected (reason %d), trying again in 5 s", event->reason);
        esp_timer_stop(retry_timer); /* An error here only means it wasn't running */
        ESP_ERROR_CHECK(esp_timer_start_once(retry_timer, RETRY_US));
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        connected = true;
        ESP_LOGI(TAG, "connected");
    } else if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
        connected = false;
    }
}

void wifi_start(void) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    const esp_timer_create_args_t timer = {.callback = retry, .name = "wifi_retry"};
    ESP_ERROR_CHECK(esp_timer_create(&timer, &retry_timer));

    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    /* The settings are built in, so don't also keep a copy in flash. */
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(
        esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL, NULL));
    ESP_ERROR_CHECK(
        esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, on_event, NULL, NULL));

    /* These fields don't need a terminating zero when they are full. */
    wifi_config_t config = {0};
    _Static_assert(sizeof CONFIG_LAUNDRY_WIFI_SSID - 1U <= sizeof config.sta.ssid,
                   "The Wi-Fi name can be at most 32 characters");
    _Static_assert(sizeof CONFIG_LAUNDRY_WIFI_PASSWORD - 1U <= sizeof config.sta.password,
                   "The Wi-Fi password can be at most 64 characters");
    memcpy(config.sta.ssid, CONFIG_LAUNDRY_WIFI_SSID, sizeof CONFIG_LAUNDRY_WIFI_SSID - 1U);
    memcpy(config.sta.password, CONFIG_LAUNDRY_WIFI_PASSWORD,
           sizeof CONFIG_LAUNDRY_WIFI_PASSWORD - 1U);
    /* With a password, refuse to join an open network that has the same name. */
    config.sta.threshold.authmode =
        sizeof CONFIG_LAUNDRY_WIFI_PASSWORD > 1U ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

bool wifi_connected(void) {
    return connected;
}
