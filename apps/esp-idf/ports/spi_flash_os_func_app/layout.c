/* The C types and constants spi_flash_os_func_app.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include <sys/lock.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_private/spi_share_hw_ctrl.h"
#include "hal/spi_types.h"
#include "sdkconfig.h"
#include "soc/soc_caps.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_flash_os_functions_t, start, 0); AT(esp_flash_os_functions_t, end, 4); AT(esp_flash_os_functions_t, region_protected, 8); AT(esp_flash_os_functions_t, delay_us, 12);
AT(esp_flash_os_functions_t, get_temp_buffer, 16); AT(esp_flash_os_functions_t, release_temp_buffer, 20); AT(esp_flash_os_functions_t, check_yield, 24);
AT(esp_flash_os_functions_t, yield, 28); AT(esp_flash_os_functions_t, get_system_time, 32); AT(esp_flash_os_functions_t, set_flash_op_status, 36);
_Static_assert(sizeof(esp_flash_os_functions_t) == 40, "esp_flash_os_functions_t");
AT(esp_flash_t, os_func, 8); AT(esp_flash_t, os_func_data, 12);
_Static_assert(SPI1_HOST == 0 && SPI2_HOST == 1 && SPI3_HOST == 2 && SOC_SPI_PERIPH_NUM == 3, "hosts");
_Static_assert(MALLOC_CAP_INTERNAL == 1 << 11 && MALLOC_CAP_8BIT == 1 << 2 && taskSCHEDULER_RUNNING == 2 && portMAX_DELAY == 0xffffffff, "caps and FreeRTOS");
_Static_assert(SPI_FLASH_YIELD_REQ_YIELD == 1 && SPI_FLASH_OS_IS_ERASING_STATUS_FLAG == 1 && portTICK_PERIOD_MS == 1000 / CONFIG_FREERTOS_HZ, "flags");
_Static_assert(ESP_ERR_TIMEOUT == 0x107 && ESP_ERR_NOT_ALLOWED == 0x10D && ESP_ERR_NOT_SUPPORTED == 0x106 && sizeof(_lock_t) == 4, "esp_err_t");
#if CONFIG_SPI_FLASH_AUTO_SUSPEND || CONFIG_SPIRAM_FETCH_INSTRUCTIONS || CONFIG_SPIRAM_RODATA || CONFIG_SPI_FLASH_DISABLE_SCHEDULER_IN_SUSPEND
#error "the port has only what spi_flash_os_func_app.c does on the ESP32"
#endif
