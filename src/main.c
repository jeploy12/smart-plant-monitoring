
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"

#include "esp_log.h"
#include "esp_err.h"
#include "esp_adc/adc_oneshot.h"

#include "driver/gpio.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "dht11.h"
#include "telegram.h"
#include "discord.h"
#include "ntfy.h"
#include "ifttt.h"
#include "gmail_config.h"

/* PIN MAPPING */
#define SENSOR_ADC_CHANNEL ADC_CHANNEL_4
#define DHT_PIN            GPIO_NUM_13

/* SYSTEM SETTINGS */
#define DRY_THRESHOLD       30
#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_WAIT_MS        15000

/* NOTIFICATION TASK SETTINGS */
#define NOTIFICATION_QUEUE_SIZE  3
#define NOTIFICATION_STACK_SIZE  (16 * 1024)
#define NOTIFICATION_PRIORITY    5

static const char *TAG = "SMART_PLANT";

static EventGroupHandle_t wifi_event_group;
static QueueHandle_t notification_queue;

/* ALERT DATA STRUCTURE */
typedef struct {
    int moisture;
    float temperature;
    float humidity;
    bool dht_valid;
} alert_data_t;


/* WIFI EVENT HANDLER */
static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        xEventGroupClearBits(
            wifi_event_group,
            WIFI_CONNECTED_BIT
        );

        ESP_LOGW(TAG, "Wi-Fi disconnected. Reconnecting...");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP)
    {
        xEventGroupSetBits(
            wifi_event_group,
            WIFI_CONNECTED_BIT
        );

        ESP_LOGI(TAG, "Wi-Fi connected!");
    }
}


/* WIFI INITIALIZATION */
static void wifi_init(void)
{
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);

    wifi_event_group = xEventGroupCreate();

    if (wifi_event_group == NULL)
    {
        ESP_LOGE(TAG, "Failed to create Wi-Fi event group");
        abort();
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            wifi_event_handler,
            NULL
        )
    );

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            wifi_event_handler,
            NULL
        )
    );

    wifi_config_t wifi_config = {0};

    snprintf(
        (char *)wifi_config.sta.ssid,
        sizeof(wifi_config.sta.ssid),
        "%s",
        WIFI_SSID
    );

    snprintf(
        (char *)wifi_config.sta.password,
        sizeof(wifi_config.sta.password),
        "%s",
        WIFI_PASSWORD
    );

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(
        esp_wifi_set_config(WIFI_IF_STA, &wifi_config)
    );

    ESP_ERROR_CHECK(esp_wifi_start());
}


/* SEND ALERT TO ALL FOUR CHANNELS */
static void send_all_alerts(
    int moisture,
    float temperature,
    float humidity,
    bool dht_valid)
{
    char message[256];

    if (dht_valid)
    {
        snprintf(
            message,
            sizeof(message),
            "SMART PLANT MONITOR ALERT!\n"
            "DRY SOIL DETECTED!\n"
            "Soil Moisture: %d%%\n"
            "Temperature: %.1f C\n"
            "Humidity: %.1f%%\n"
            "Please check and water your plant.",
            moisture,
            temperature,
            humidity
        );
    }
    else
    {
        snprintf(
            message,
            sizeof(message),
            "SMART PLANT MONITOR ALERT!\n"
            "DRY SOIL DETECTED!\n"
            "Soil Moisture: %d%%\n"
            "DHT11: NO DETECTION\n"
            "Please check and water your plant.",
            moisture
        );
    }

    ESP_LOGW(TAG, "Sending alerts to all four apps...");

    /* TELEGRAM */
    esp_err_t telegram_result =
        telegram_send_message(message);

    ESP_LOGI(
        TAG,
        "Telegram: %s",
        telegram_result == ESP_OK ? "SUCCESS" : "FAILED"
    );

    /* DISCORD */
    esp_err_t discord_result =
        discord_send_message(message);

    ESP_LOGI(
        TAG,
        "Discord: %s",
        discord_result == ESP_OK ? "SUCCESS" : "FAILED"
    );

    /* NTFY */
    esp_err_t ntfy_result =
        ntfy_send_message(message);

    ESP_LOGI(
        TAG,
        "ntfy: %s",
        ntfy_result == ESP_OK ? "SUCCESS" : "FAILED"
    );

    /* GMAIL VIA IFTTT */
    esp_err_t gmail_result =
        ifttt_send_alert(
            moisture,
            dht_valid ? temperature : 0.0f,
            dht_valid ? humidity : 0.0f
        );

    ESP_LOGI(
        TAG,
        "Gmail via IFTTT: %s",
        gmail_result == ESP_OK ? "SUCCESS" : "FAILED"
    );

    ESP_LOGI(TAG, "Notification processing completed.");
}


/* DEDICATED NOTIFICATION TASK */
static void notification_task(void *pvParameters)
{
    alert_data_t alert;

    ESP_LOGI(TAG, "Notification task started!");

    while (1)
    {
        if (xQueueReceive(
                notification_queue,
                &alert,
                portMAX_DELAY) == pdTRUE)
        {
            ESP_LOGI(TAG, "Alert received from queue.");

            xEventGroupWaitBits(
                wifi_event_group,
                WIFI_CONNECTED_BIT,
                pdFALSE,
                pdTRUE,
                portMAX_DELAY
            );

            ESP_LOGI(TAG, "Notification task processing alert.");

            send_all_alerts(
                alert.moisture,
                alert.temperature,
                alert.humidity,
                alert.dht_valid
            );

            ESP_LOGI(TAG, "Alert task cycle finished.");
        }
    }
}


/* MAIN APPLICATION */
void app_main(void)
{
    /* INITIALIZE WIFI */
    wifi_init();

    ESP_LOGI(TAG, "Waiting for Wi-Fi...");

    EventBits_t bits = xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT,
        pdFALSE,
        pdTRUE,
        pdMS_TO_TICKS(WIFI_WAIT_MS)
    );

    if (!(bits & WIFI_CONNECTED_BIT))
    {
        ESP_LOGW(
            TAG,
            "Wi-Fi not connected yet. Continuing local monitoring."
        );
    }

    /* CREATE NOTIFICATION QUEUE */
    notification_queue = xQueueCreate(
        NOTIFICATION_QUEUE_SIZE,
        sizeof(alert_data_t)
    );

    if (notification_queue == NULL)
    {
        ESP_LOGE(TAG, "Failed to create notification queue");
        return;
    }

    /* CREATE NOTIFICATION TASK */
    BaseType_t task_result = xTaskCreate(
        notification_task,
        "notification_task",
        NOTIFICATION_STACK_SIZE,
        NULL,
        NOTIFICATION_PRIORITY,
        NULL
    );

    if (task_result != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to create notification task");
        return;
    }

    /* INITIALIZE ADC */
    adc_oneshot_unit_handle_t adc_handle;

    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
    };

    ESP_ERROR_CHECK(
        adc_oneshot_new_unit(
            &init_config,
            &adc_handle
        )
    );

    adc_oneshot_chan_cfg_t adc_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            adc_handle,
            SENSOR_ADC_CHANNEL,
            &adc_config
        )
    );

    /* INITIALIZE DHT11 */
    ESP_ERROR_CHECK(dht_init(DHT_PIN));

    ESP_LOGI(TAG, "Smart Plant Monitor Started!");
    ESP_LOGI(TAG, "Soil moisture monitoring is active.");

    bool was_dry = false;
    bool dry_logged = false;

    /* MAIN MONITORING LOOP */
    while (1)
    {
        int raw_value = 0;

        esp_err_t adc_result = adc_oneshot_read(
            adc_handle,
            SENSOR_ADC_CHANNEL,
            &raw_value
        );

        if (adc_result != ESP_OK)
        {
            ESP_LOGE(
                TAG,
                "ADC reading failed: %s",
                esp_err_to_name(adc_result)
            );

            vTaskDelay(pdMS_TO_TICKS(2000));
            continue;
        }

        /* TEMPORARY MOISTURE SCALING */
        int moisture = (raw_value * 100) / 4095;

        ESP_LOGI(
            TAG,
            "ADC raw: %d | Moisture: %d%%",
            raw_value,
            moisture
        );

        /* READ DHT11 */
        dht_reading_t reading = {0};

        esp_err_t dht_result = dht_read(&reading);

        bool dht_valid = (dht_result == ESP_OK);

        if (dht_valid)
        {
            ESP_LOGI(
                TAG,
                "Temperature: %.1f C | Humidity: %.1f%%",
                reading.temperature,
                reading.humidity
            );
        }
        else
        {
            ESP_LOGW(TAG, "DHT11: NO DETECTION");
        }

        /* DRY SOIL DETECTION */
        if (moisture < DRY_THRESHOLD && !was_dry)
        {
            if (!dry_logged)
            {
                ESP_LOGW(TAG, "DRY SOIL DETECTED!");
                dry_logged = true;
            }

            if (xEventGroupGetBits(wifi_event_group) &
                WIFI_CONNECTED_BIT)
            {
                alert_data_t new_alert = {
                    .moisture = moisture,
                    .temperature = dht_valid ? reading.temperature : 0.0f,
                    .humidity = dht_valid ? reading.humidity : 0.0f,
                    .dht_valid = dht_valid
                };

                if (xQueueSend(
                        notification_queue,
                        &new_alert,
                        0) == pdTRUE)
                {
                    was_dry = true;

                    ESP_LOGI(
                        TAG,
                        "Alert successfully added to notification queue."
                    );
                }
                else
                {
                    ESP_LOGW(
                        TAG,
                        "Notification queue full. Will retry."
                    );
                }
            }
            else
            {
                ESP_LOGW(
                    TAG,
                    "Dry soil detected but Wi-Fi is down. Will retry."
                );
            }
        }

        /* RESET ALERT WHEN MOISTURE RECOVERS */
        else if (moisture >= DRY_THRESHOLD + 5)
        {
            if (was_dry || dry_logged)
            {
                ESP_LOGI(
                    TAG,
                    "Soil moisture recovered. Alert reset."
                );
            }

            was_dry = false;
            dry_logged = false;
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
