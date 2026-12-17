#ifndef NTFY_H
#define NTFY_H

#include "esp_err.h"

esp_err_t ntfy_send_message(const char *message);

#endif