/* The C types and constants task_wdt.blood spells out, checked by the compiler that builds IDF. The watchdog's own records
   are the C file's own structs, so nothing else reads them. */
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_private/esp_task_wdt.h"
#include "esp_private/freertos_debug.h"

_Static_assert(sizeof(esp_task_wdt_config_t) == 12 && offsetof(esp_task_wdt_config_t, idle_core_mask) == 4 && offsetof(esp_task_wdt_config_t, trigger_panic) == 8, "esp_task_wdt_config_t");
_Static_assert(sizeof(TaskSnapshot_t) == 12 && offsetof(TaskSnapshot_t, pxTopOfStack) == 4, "TaskSnapshot_t");
_Static_assert(sizeof(twdt_ctx_t) == 4 && sizeof(TaskHandle_t) == 4 && sizeof(bool) == 1 && ESP_RST_TASK_WDT == 6, "handles");
_Static_assert(sizeof(portMUX_TYPE) == 8 && portMUX_FREE_VAL == 0xB33FFFFF && pdTRUE == 1 && CONFIG_FREERTOS_NUMBER_OF_CORES <= 2, "FreeRTOS");
_Static_assert(ESP_FAIL == -1 && ESP_ERR_NO_MEM == 0x101 && ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_INVALID_STATE == 0x103 && ESP_ERR_NOT_FOUND == 0x105, "esp_err_t");
