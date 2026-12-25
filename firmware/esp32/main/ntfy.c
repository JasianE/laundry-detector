#include "ntfy.h"

#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "sdkconfig.h"

#define TIMEOUT_MS 10000

static const char *TAG = "ntfy";

bool ntfy_send(const char *title, const char *message) {
    const esp_http_client_config_t config = {
        .url = CONFIG_LAUNDRY_NTFY_SERVER "/" CONFIG_LAUNDRY_NTFY_TOPIC,
        .method = HTTP_METHOD_POST,
        .timeout_ms = TIMEOUT_MS,
        .crt_bundle_attach = esp_crt_bundle_attach, /* Check the certificate */
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "could not start the request");
        return false;
    }

    esp_err_t err = esp_http_client_set_header(client, "Title", title);
    if (err == ESP_OK) {
        /* ESP-IDF 6.1 fails in set_post_field() if this isn't set first. */
        err = esp_http_client_set_header(client, "Content-Type", "text/plain");
    }
    if (err == ESP_OK) {
        err = esp_http_client_set_post_field(client, message, (int)strlen(message));
    }
    if (err == ESP_OK) {
        err = esp_http_client_perform(client);
    }
    const int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    /* Don't log the topic: it works like a password. */
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "request failed: %s", esp_err_to_name(err));
        return false;
    }
    if (status != 200) {
        ESP_LOGE(TAG, "server refused the alert: HTTP %d", status);
        return false;
    }
    ESP_LOGI(TAG, "alert sent");
    return true;
}
