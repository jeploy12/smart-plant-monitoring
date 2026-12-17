#ifndef DISCORD_H
#define DISCORD_H

#include "esp_err.h"

esp_err_t discord_send_message(const char *message);

#endif