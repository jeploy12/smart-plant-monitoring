
#ifndef DHT11_H
#define DHT11_H

#include "esp_err.h"
#include "driver/gpio.h"

typedef struct {
    float temperature;
    float humidity;
} dht_reading_t;

esp_err_t dht_init(gpio_num_t pin);
esp_err_t dht_read(dht_reading_t *reading);

#endif
