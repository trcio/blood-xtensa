#pragma once
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_net_stack.h"
#include "esp_partition.h"
#include "esp_phy.h"
#include "esp_phy_init.h"
#include "esp_private/phy.h"
#include "esp_private/wifi.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_wifi_netif.h"
#include "nvs.h"
#include "nvs_flash.h"

#define say(format, ...) printf("= " format "\n", ##__VA_ARGS__)
uint32_t crc(const void *data, size_t bytes);
extern bool traces;
/* The answers_at'th call of answers_for answers answers_with. */
extern const char *answers_for;
extern int answers_at, answers_with, is_running, cal_version;
extern esp_reset_reason_t last_reset;
extern wifi_rxcb_t receivers[3];
