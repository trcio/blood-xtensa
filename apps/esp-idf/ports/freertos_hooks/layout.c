/* The C constants freertos_hooks.blood spells out, checked by the compiler that builds IDF. */
#include "freertos/FreeRTOS.h"
#include "esp_err.h"
#include "esp_freertos_hooks.h"

_Static_assert(CONFIG_FREERTOS_NUMBER_OF_CORES <= 2 && sizeof(esp_freertos_idle_cb_t) == 4 && sizeof(esp_freertos_tick_cb_t) == 4, "the hooks");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF && sizeof(UBaseType_t) == 4, "FreeRTOS");
_Static_assert(ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_NO_MEM == 0x101, "esp_err_t");
