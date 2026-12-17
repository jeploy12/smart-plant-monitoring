
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/portmacro.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

static gpio_num_t dht_pin;

static portMUX_TYPE dht_mux =
    portMUX_INITIALIZER_UNLOCKED;

static int wait_level(int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();

    while (gpio_get_level(dht_pin) != level) {
        if ((esp_timer_get_time() - start) >= timeout_us) {
            return -1;
        }
    }

    return (int)(esp_timer_get_time() - start);
}

esp_err_t dht_init(gpio_num_t pin)
{
    dht_pin = pin;

    gpio_reset_pin(dht_pin);
    gpio_set_direction(dht_pin, GPIO_MODE_INPUT_OUTPUT_OD);
    gpio_set_pull_mode(dht_pin, GPIO_PULLUP_ONLY);
    gpio_set_level(dht_pin, 1);

    printf("DHT11 initialized on GPIO %d\n", pin);

    return ESP_OK;
}

esp_err_t dht_read(dht_reading_t *reading)
{
    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t data[5] = {0};
    esp_err_t result = ESP_OK;
    const char *error_message = NULL;

    /* SEND START SIGNAL */
    gpio_set_direction(dht_pin, GPIO_MODE_OUTPUT_OD);
    gpio_set_level(dht_pin, 0);

    vTaskDelay(pdMS_TO_TICKS(20));

    /* RELEASE DATA LINE */
    gpio_set_level(dht_pin, 1);
    esp_rom_delay_us(30);

    gpio_set_direction(dht_pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode(dht_pin, GPIO_PULLUP_ONLY);

    /*
     * Protect the timing-sensitive sensor communication
     * from task switching and local interrupts.
     */
    portENTER_CRITICAL(&dht_mux);

    /* SENSOR RESPONSE */
    if (wait_level(0, 120) < 0) {
        error_message = "FAILED at response LOW";
        result = ESP_FAIL;
        goto cleanup;
    }

    if (wait_level(1, 120) < 0) {
        error_message = "FAILED at response HIGH";
        result = ESP_FAIL;
        goto cleanup;
    }

    if (wait_level(0, 120) < 0) {
        error_message = "FAILED at response DATA LOW";
        result = ESP_FAIL;
        goto cleanup;
    }

    /* READ 40 DATA BITS */
    for (int i = 0; i < 40; i++) {

        if (wait_level(1, 100) < 0) {
            char message[64];
            snprintf(
                message,
                sizeof(message),
                "Failed reading bit %d HIGH",
                i
            );

            portEXIT_CRITICAL(&dht_mux);
            printf("DHT11: %s\n", message);
            return ESP_FAIL;
        }

        int high_time = wait_level(0, 100);

        if (high_time < 0) {
            char message[64];
            snprintf(
                message,
                sizeof(message),
                "Failed reading bit %d LOW",
                i
            );

            portEXIT_CRITICAL(&dht_mux);
            printf("DHT11: %s\n", message);
            return ESP_FAIL;
        }

        data[i / 8] <<= 1;

        if (high_time > 40) {
            data[i / 8] |= 1;
        }
    }

cleanup:

    portEXIT_CRITICAL(&dht_mux);

    if (result != ESP_OK) {
        printf("DHT11: %s\n", error_message);
        return result;
    }

    /* CHECKSUM VALIDATION */
    uint8_t checksum =
        (data[0] + data[1] + data[2] + data[3]) & 0xFF;

    if (checksum != data[4]) {
        printf("DHT11: CHECKSUM ERROR\n");
        return ESP_ERR_INVALID_CRC;
    }

    /* CONVERT SENSOR DATA */
    reading->humidity =
        data[0] + (data[1] / 10.0f);

    reading->temperature =
        data[2] + (data[3] / 10.0f);

    printf("DHT11: Reading successful!\n");

    return ESP_OK;
}
