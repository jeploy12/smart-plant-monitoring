
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

#include "ifttt.h"
#include "ifttt_config.h"

static const char *TAG = "IFTTT";

esp_err_t ifttt_send_alert(
    int moisture,
    float temperature,
    float humidity)
{
    char url[512];
    char post_data[256];

    snprintf(url, sizeof(url),
        "https://maker.ifttt.com/trigger/%s/with/key/%s",
        IFTTT_EVENT_NAME,
        IFTTT_WEBHOOK_KEY);

    snprintf(post_data, sizeof(post_data),
        "{\"value1\":%d,\"value2\":%.1f,\"value3\":%.1f}",
        moisture, temperature, humidity);

    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 15000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
        return ESP_FAIL;

    esp_http_client_set_header(
        client, "Content-Type", "application/json");

    esp_http_client_set_post_field(
        client, post_data, strlen(post_data));

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);

        ESP_LOGI(TAG, "IFTTT HTTP Status: %d", status);

        if (status != 200)
            err = ESP_FAIL;
    } else {
        ESP_LOGE(TAG, "IFTTT failed: %s",
                 esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);

    return err;
}
