
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

#include "telegram.h"
#include "telegram_config.h"

static const char *TAG = "TELEGRAM";

/* ESCAPE TEXT FOR VALID JSON */
static bool json_escape(
    const char *input,
    char *output,
    size_t output_size)
{
    if (input == NULL || output == NULL || output_size == 0)
        return false;

    size_t j = 0;

    for (size_t i = 0; input[i] != '\0'; i++)
    {
        const char *replacement = NULL;
        char unicode_escape[7];

        switch (input[i])
        {
            case '\"':
                replacement = "\\\"";
                break;

            case '\\':
                replacement = "\\\\";
                break;

            case '\n':
                replacement = "\\n";
                break;

            case '\r':
                replacement = "\\r";
                break;

            case '\t':
                replacement = "\\t";
                break;

            default:
                if ((unsigned char)input[i] < 0x20)
                {
                    snprintf(
                        unicode_escape,
                        sizeof(unicode_escape),
                        "\\u%04x",
                        (unsigned char)input[i]
                    );

                    replacement = unicode_escape;
                }
                break;
        }

        if (replacement != NULL)
        {
            size_t len = strlen(replacement);

            if (j + len >= output_size)
                return false;

            memcpy(output + j, replacement, len);
            j += len;
        }
        else
        {
            if (j + 1 >= output_size)
                return false;

            output[j++] = input[i];
        }
    }

    output[j] = '\0';

    return true;
}

/* HTTP RESPONSE HANDLER */
static esp_err_t telegram_http_event(
    esp_http_client_event_t *event)
{
    if (event->event_id == HTTP_EVENT_ON_DATA &&
        event->data != NULL &&
        event->data_len > 0)
    {
        ESP_LOGI(
            TAG,
            "Telegram response: %.*s",
            event->data_len,
            (char *)event->data
        );
    }

    return ESP_OK;
}

/* SEND TELEGRAM MESSAGE */
esp_err_t telegram_send_message(const char *message)
{
    if (message == NULL)
        return ESP_ERR_INVALID_ARG;

    char url[512];
    char escaped_message[1536];
    char escaped_chat_id[256];
    char post_data[2048];

    /* ESCAPE MESSAGE */
    if (!json_escape(
            message,
            escaped_message,
            sizeof(escaped_message)))
    {
        ESP_LOGE(TAG, "Message is too long for JSON buffer");
        return ESP_ERR_INVALID_SIZE;
    }

    /* ESCAPE CHAT ID */
    if (!json_escape(
            TELEGRAM_CHAT_ID,
            escaped_chat_id,
            sizeof(escaped_chat_id)))
    {
        ESP_LOGE(TAG, "Invalid Telegram Chat ID");
        return ESP_ERR_INVALID_SIZE;
    }

    /* BUILD TELEGRAM URL */
    snprintf(
        url,
        sizeof(url),
        "https://api.telegram.org/bot%s/sendMessage",
        TELEGRAM_BOT_TOKEN
    );

    /* BUILD VALID JSON */
    int body_length = snprintf(
        post_data,
        sizeof(post_data),
        "{\"chat_id\":\"%s\",\"text\":\"%s\"}",
        escaped_chat_id,
        escaped_message
    );

    if (body_length < 0 ||
        body_length >= sizeof(post_data))
    {
        ESP_LOGE(TAG, "Telegram request body too large");
        return ESP_ERR_INVALID_SIZE;
    }

    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 15000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .event_handler = telegram_http_event,
    };

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
    {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return ESP_FAIL;
    }

    esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json"
    );

    esp_http_client_set_post_field(
        client,
        post_data,
        body_length
    );

    ESP_LOGI(TAG, "Sending Telegram notification...");

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK)
    {
        int status =
            esp_http_client_get_status_code(client);

        ESP_LOGI(
            TAG,
            "Telegram HTTP Status: %d",
            status
        );

        if (status == 200)
        {
            ESP_LOGI(TAG, "Telegram notification sent!");
        }
        else
        {
            ESP_LOGE(
                TAG,
                "Telegram API rejected the request. HTTP %d",
                status
            );

            err = ESP_FAIL;
        }
    }
    else
    {
        ESP_LOGE(
            TAG,
            "Telegram connection failed: %s",
            esp_err_to_name(err)
        );
    }

    esp_http_client_cleanup(client);

    return err;
}
