#include "wifiap.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include "stdio.h"
#include <string.h>

void wifiap_event_handler(void *event_handler_arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_id == WIFI_EVENT_AP_STACONNECTED)
    {
        wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *)event_data;
        printf("-------> Station joined, AID=%d <-------\n", event->aid);
    }
    else if (event_id == WIFI_EVENT_AP_STADISCONNECTED)
    {
        wifi_event_ap_stadisconnected_t *event = (wifi_event_ap_stadisconnected_t *)event_data;
        printf("-------> Station left, AID=%d <-------\n", event->aid);
    }
}

void wifiap_init(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&wifi_cfg);

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifiap_event_handler, NULL);
    esp_wifi_set_mode(WIFI_MODE_AP);

    wifi_config_t wifi_config = {
        .ap = {
            .ssid = AP_SSID,
            .ssid_len = strlen(AP_SSID),
            .channel = 1,
            .password = AP_PWD,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK},
    };

    if (strlen(AP_PWD) == 0)
    {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    esp_wifi_start();

    printf("-------> ESP32 AP Mode Started! <-------\n");
    printf("-------> 1. Please connect your phone to WiFi: %s <-------\n", AP_SSID);
    printf("-------> 2. Password: %s <-------\n", AP_PWD);
    printf("-------> 3. Open browser and visit: http://192.168.4.1 <-------\n");
}