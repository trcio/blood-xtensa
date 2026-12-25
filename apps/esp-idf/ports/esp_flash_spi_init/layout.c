/* The C types, registers and constants esp_flash_spi_init.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_flash.h"
#include "esp_flash_spi_init.h"
#include "esp_heap_caps.h"
#include "esp_private/spi_share_hw_ctrl.h"
#include "esp_rom_spiflash.h"
#include "hal/esp_flash_err.h"
#include "hal/spi_flash_hal.h"
#include "hal/spi_flash_ll.h"
#include "memspi_host_driver.h"
#include "sdkconfig.h"
#include "soc/gpio_reg.h"
#include "soc/gpio_struct.h"
#include "soc/io_mux_reg.h"
#include "soc/soc_caps.h"
#include "soc/spi_periph.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type " " #field)
AT(esp_flash_t, host, 0); AT(esp_flash_t, chip_drv, 4); AT(esp_flash_t, os_func, 8); AT(esp_flash_t, os_func_data, 12); AT(esp_flash_t, read_mode, 16);
AT(esp_flash_t, size, 20); AT(esp_flash_t, chip_id, 24);
_Static_assert(sizeof(esp_flash_t) == 32 && sizeof(memspi_host_inst_t) == 48, "esp_flash_t, memspi_host_inst_t");
AT(esp_flash_os_functions_t, start, 0); AT(esp_flash_os_functions_t, end, 4); AT(esp_rom_spiflash_chip_t, chip_size, 4);
AT(esp_flash_spi_device_config_t, host_id, 0); AT(esp_flash_spi_device_config_t, cs_io_num, 4); AT(esp_flash_spi_device_config_t, io_mode, 8);
AT(esp_flash_spi_device_config_t, input_delay_ns, 16); AT(esp_flash_spi_device_config_t, cs_id, 20); AT(esp_flash_spi_device_config_t, freq_mhz, 24);
AT(memspi_host_config_t, extra_dummy, 0); AT(memspi_host_config_t, cs_hold, 4); AT(memspi_host_config_t, cs_setup, 8); AT(memspi_host_config_t, clock_config, 12);
AT(memspi_host_config_t, iomux, 16); AT(memspi_host_config_t, input_delay_ns, 20); AT(memspi_host_config_t, host_id, 28); AT(memspi_host_config_t, cs_num, 32);
AT(memspi_host_config_t, auto_sus_en, 36); AT(memspi_host_config_t, octal_mode_en, 37); AT(memspi_host_config_t, using_timing_tuning, 38); AT(memspi_host_config_t, default_io_mode, 40);
AT(memspi_host_config_t, freq_mhz, 44); AT(memspi_host_config_t, clock_src_freq, 48); AT(memspi_host_config_t, tsus_val, 52); AT(memspi_host_config_t, auto_waiti_pes, 53);
_Static_assert(sizeof(memspi_host_config_t) == 56 && SPI_FLASH_LL_CLOCK_FREQUENCY_MHZ == 80, "memspi_host_config_t");
AT(spi_signal_conn_t, spid_in, 6); AT(spi_signal_conn_t, spiq_in, 7); AT(spi_signal_conn_t, spiwp_in, 8); AT(spi_signal_conn_t, spihd_in, 9);
AT(spi_signal_conn_t, spics_out, 10); AT(spi_signal_conn_t, spics_in, 13); AT(spi_signal_conn_t, func, 24);
_Static_assert(sizeof(spi_signal_conn_t) == 32 && sizeof(spi_bus_lock_dev_config_t) == 4 && SPI_BUS_LOCK_DEV_FLAG_CS_REQUIRED == 1, "SPI buses");
_Static_assert(SPI1_HOST == 0 && SOC_SPI_PERIPH_CS_NUM(0) == 3 && SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x030EFFFFFFULL, "SPI buses and pins");
_Static_assert(GPIO_ENABLE_W1TS_REG == 0x3ff44024 && GPIO_ENABLE1_W1TS_REG == 0x3ff44030 && GPIO_PIN0_REG == 0x3ff44088 && GPIO_FUNC0_IN_SEL_CFG_REG == 0x3ff44130, "GPIO");
_Static_assert(GPIO_PIN0_PAD_DRIVER_S == 2 && GPIO_SIG0_IN_SEL_S == 7, "GPIO");
_Static_assert(DR_REG_IO_MUX_BASE == 0x3ff49000 && FUN_IE == 1 << 9 && MCU_SEL_S == 12 && MCU_SEL_V == 7 && PIN_FUNC_GPIO == 2, "IO_MUX");
_Static_assert(SPI_FLASH_QIO == 5 && SPI_FLASH_QOUT == 4 && SPI_FLASH_DIO == 3 && SPI_FLASH_DOUT == 2, "esp_flash_io_mode_t");
_Static_assert(MALLOC_CAP_INTERNAL == 1 << 11 && MALLOC_CAP_8BIT == 1 << 2 && MALLOC_CAP_DEFAULT == 0x1000 && ESP_ERR_FLASH_SIZE_NOT_MATCH == 0x104, "caps and errors");
#if !(CONFIG_ESPTOOLPY_FLASHFREQ_80M || CONFIG_ESPTOOLPY_FLASHFREQ_40M || CONFIG_ESPTOOLPY_FLASHFREQ_26M || CONFIG_ESPTOOLPY_FLASHFREQ_20M)
#error "a flash speed the port doesn't know"
#endif
#if !(CONFIG_ESPTOOLPY_FLASHMODE_QIO || CONFIG_ESPTOOLPY_FLASHMODE_QOUT || CONFIG_ESPTOOLPY_FLASHMODE_DIO || CONFIG_ESPTOOLPY_FLASHMODE_DOUT)
#error "a flash mode the port doesn't know"
#endif
#if CONFIG_ESPTOOLPY_FLASH_MODE_AUTO_DETECT || SOC_SPI_MEM_SUPPORT_TIMING_TUNING || CONFIG_SPI_FLASH_AUTO_SUSPEND || CONFIG_SPI_FLASH_HPM_DC_ON || CONFIG_ESP_LDO_RESERVE_SPI_NOR_FLASH || CONFIG_SPI_FLASH_ROM_IMPL
#error "the port has only what esp_flash_spi_init.c does on the ESP32"
#endif
