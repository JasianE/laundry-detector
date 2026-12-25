idf_component_register(
    SRCS "main.c" "link_protocol.c" "ntfy.c" "wifi.c"
    PRIV_REQUIRES esp_driver_gpio esp_driver_uart esp_event esp_http_client
                  esp_netif esp_timer esp_wifi mbedtls nvs_flash
)
