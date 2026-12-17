#ifndef IFTTT_H
#define IFTTT_H

#include "esp_err.h"

esp_err_t ifttt_send_alert(
    int moisture,
    float temperature,
    float humidity
);

#endif