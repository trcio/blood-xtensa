/* The C types and constants flash_ops.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "sdkconfig.h"
#include "esp_err.h"
#include "esp_private/cache_utils.h"
#include "esp_private/spi_flash_os.h"
#include "esp_rom_efuse.h"
#include "soc/soc_caps.h"
#include "soc/spi_pins.h"
#include "spi_flash_mmap.h"

_Static_assert(sizeof(spi_flash_guard_funcs_t) == 8 && offsetof(spi_flash_guard_funcs_t, start) == 0 && offsetof(spi_flash_guard_funcs_t, end) == 4, "spi_flash_guard_funcs_t");
_Static_assert(ESP_MSPI_IO_CLK == 0 && ESP_MSPI_IO_Q == 1 && ESP_MSPI_IO_D == 2 && ESP_MSPI_IO_CS0 == 3 && ESP_MSPI_IO_HD == 4 && ESP_MSPI_IO_WP == 5, "esp_mspi_io_t");
#if CONFIG_SPIRAM
_Static_assert(ESP_MSPI_IO_CS1 == 6 && ESP_MSPI_IO_MAX == 7, "esp_mspi_io_t");
#else
_Static_assert(ESP_MSPI_IO_MAX == 6, "esp_mspi_io_t");
#endif
_Static_assert(MSPI_IOMUX_PIN_NUM_CLK == 6 && MSPI_IOMUX_PIN_NUM_MISO == 7 && MSPI_IOMUX_PIN_NUM_MOSI == 8 && MSPI_IOMUX_PIN_NUM_CS0 == 11, "pins");
_Static_assert(MSPI_IOMUX_PIN_NUM_HD == 9 && MSPI_IOMUX_PIN_NUM_WP == 10 && ESP_ROM_EFUSE_FLASH_DEFAULT_SPI == 0, "pins");
#if !SOC_SPI_MEM_SUPPORT_CONFIG_GPIO_BY_EFUSE || SOC_SPI_MEM_SUPPORT_OPI_MODE || CONFIG_SPI_FLASH_HPM_ON || CONFIG_SPI_FLASH_ROM_IMPL
#error "the port has only what flash_ops.c does on the ESP32"
#endif
