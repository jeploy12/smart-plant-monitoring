#ifndef TELEGRAM_H
#define TELEGRAM_H

#include "esp_err.h"

esp_err_t telegram_send_message(const char *message);

#endif