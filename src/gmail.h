#ifndef GMAIL_H
#define GMAIL_H

#include "esp_err.h"

esp_err_t gmail_send_message(const char *subject, const char *message);

#endif