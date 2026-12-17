
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

#include "ntfy.h"
#include "ntfy_config.h"

static const char *TAG = "NTFY";

esp_err_t ntfy_send_message(const char *message)
{
    if (message == NULL)
        return ESP_ERR_INVALID_ARG;

    char url[512];

    snprintf(url, sizeof(url), "%s/%s",
             NTFY_SERVER, NTFY_TOPIC);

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
        client, "Content-Type", "text/plain");

    esp_http_client_set_post_field(
        client, message, strlen(message));

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);

        ESP_LOGI(TAG, "ntfy HTTP Status: %d", status);

        if (status != 200 && status != 201)
            err = ESP_FAIL;
    } else {
        ESP_LOGE(TAG, "ntfy failed: %s",
                 esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);

    return err;
}
