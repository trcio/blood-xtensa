/* The C types, registers and constants spi_master.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/spi_master.h"
#include "esp_clk_tree.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_private/spi_common_internal.h"
#include "esp_private/spi_share_hw_ctrl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "hal/spi_hal.h"
#include "hal/spi_ll.h"
#include "soc/soc.h"

#define ATTR(field, offset) _Static_assert(offsetof(spi_bus_attr_t, field) == (offset), "spi_bus_attr_t." #field)
ATTR(bus_cfg.data_io_default_level, 36); ATTR(bus_cfg.isr_cpu_id, 48); ATTR(bus_cfg.intr_flags, 52); ATTR(flags, 56); ATTR(max_transfer_sz, 60);
ATTR(dma_enabled, 64); ATTR(internal_mem_align_size, 68); ATTR(lock, 72);
#ifdef CONFIG_PM_ENABLE
ATTR(pm_lock, 76);
#endif
_Static_assert(sizeof(spi_dma_chan_handle_t) == 12 && offsetof(spi_dma_ctx_t, tx_dma_chan) == 0 && offsetof(spi_dma_ctx_t, rx_dma_chan) == 12, "spi_dma_ctx_t");
_Static_assert(offsetof(spi_dma_ctx_t, tx_dma_chan.chan_id) == 8 && offsetof(spi_dma_ctx_t, dmadesc_tx) == 28 && offsetof(spi_dma_ctx_t, dmadesc_rx) == 32, "spi_dma_ctx_t");
#define CFG(field, offset) _Static_assert(offsetof(spi_device_interface_config_t, field) == (offset), "spi_device_interface_config_t." #field)
CFG(command_bits, 0); CFG(address_bits, 1); CFG(dummy_bits, 2); CFG(mode, 3); CFG(clock_source, 4); CFG(duty_cycle_pos, 8); CFG(cs_ena_pretrans, 10);
CFG(cs_ena_posttrans, 12); CFG(clock_speed_hz, 16); CFG(input_delay_ns, 20); CFG(sample_point, 24); CFG(spics_io_num, 28); CFG(flags, 32); CFG(queue_size, 36);
CFG(pre_cb, 40); CFG(post_cb, 44);
_Static_assert(sizeof(spi_device_interface_config_t) == 48, "spi_device_interface_config_t");
#define TRANS(field, offset) _Static_assert(offsetof(spi_transaction_t, field) == (offset), "spi_transaction_t." #field)
TRANS(flags, 0); TRANS(cmd, 4); TRANS(addr, 8); TRANS(length, 16); TRANS(rxlength, 20); TRANS(tx_buffer, 28); TRANS(tx_data, 28); TRANS(rx_buffer, 32); TRANS(rx_data, 32);
_Static_assert(offsetof(spi_transaction_ext_t, command_bits) == 40 && offsetof(spi_transaction_ext_t, address_bits) == 41 && offsetof(spi_transaction_ext_t, dummy_bits) == 42, "spi_transaction_ext_t");
_Static_assert(sizeof(spi_hal_context_t) == 56 && offsetof(spi_hal_context_t, hw) == 0, "spi_hal_context_t");
#define DEV(field, offset) _Static_assert(offsetof(spi_hal_dev_config_t, field) == (offset), "spi_hal_dev_config_t." #field)
DEV(mode, 0); DEV(cs_setup, 4); DEV(cs_hold, 8); DEV(cs_pin_id, 12); DEV(timing_conf, 16);
_Static_assert(sizeof(spi_hal_dev_config_t) == 48 && sizeof(spi_hal_timing_conf_t) == 28, "spi_hal_dev_config_t");
#define TIMING(field, offset) _Static_assert(offsetof(spi_hal_timing_conf_t, field) == (offset), "spi_hal_timing_conf_t." #field)
TIMING(clock_reg, 0); TIMING(clock_source, 4); TIMING(source_pre_div, 8); TIMING(real_freq, 12); TIMING(timing_dummy, 16); TIMING(timing_miso_delay, 20); TIMING(rx_sample_point, 24);
#define PARAM(field, offset) _Static_assert(offsetof(spi_hal_timing_param_t, field) == (offset), "spi_hal_timing_param_t." #field)
PARAM(clk_src_hz, 0); PARAM(half_duplex, 4); PARAM(no_compensate, 8); PARAM(expected_freq, 12); PARAM(duty_cycle, 16); PARAM(input_delay_ns, 20); PARAM(use_gpio, 24);
_Static_assert(sizeof(spi_hal_timing_param_t) == 28, "spi_hal_timing_param_t");
#define HAL(field, offset) _Static_assert(offsetof(spi_hal_trans_config_t, field) == (offset), "spi_hal_trans_config_t." #field)
HAL(cmd, 0); HAL(cmd_bits, 4); HAL(addr_bits, 8); HAL(dummy_bits, 12); HAL(tx_bitlen, 16); HAL(rx_bitlen, 20); HAL(addr, 24); HAL(send_buffer, 32); HAL(rcv_buffer, 36);
HAL(line_mode.cmd_lines, 40); HAL(line_mode.addr_lines, 41); HAL(line_mode.data_lines, 42); HAL(cs_keep_active, 44);
_Static_assert(sizeof(spi_hal_trans_config_t) == 48, "spi_hal_trans_config_t");
_Static_assert(SPI_DEVICE_TXBIT_LSBFIRST == 1 && SPI_DEVICE_RXBIT_LSBFIRST == 2 && SPI_DEVICE_3WIRE == 4 && SPI_DEVICE_POSITIVE_CS == 8 && SPI_DEVICE_HALFDUPLEX == 16, "device flags");
_Static_assert(SPI_DEVICE_CLK_AS_CS == 32 && SPI_DEVICE_NO_DUMMY == 64 && SPI_DEVICE_NO_RETURN_RESULT == 256, "device flags");
_Static_assert(SPI_TRANS_MODE_DIO == 1 && SPI_TRANS_MODE_QIO == 2 && SPI_TRANS_USE_RXDATA == 4 && SPI_TRANS_USE_TXDATA == 8 && SPI_TRANS_MULTILINE_ADDR == 16, "transaction flags");
_Static_assert(SPI_TRANS_VARIABLE_CMD == 32 && SPI_TRANS_VARIABLE_ADDR == 64 && SPI_TRANS_VARIABLE_DUMMY == 128 && SPI_TRANS_CS_KEEP_ACTIVE == 256, "transaction flags");
_Static_assert(SPI_TRANS_MULTILINE_CMD == 512 && SPI_TRANS_DMA_BUFFER_ALIGN_MANUAL == 2048, "transaction flags");
_Static_assert(DEV_NUM_MAX == 6 && sizeof(spi_bus_lock_dev_config_t) == 4 && SPI_BUS_LOCK_DEV_FLAG_CS_REQUIRED == 1 && SPICOMMON_BUSFLAG_IOMUX_PINS == 2, "the bus");
_Static_assert(SPI_CLK_SRC_DEFAULT == 4 && ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0 && APB_CLK_FREQ == 80000000 && SPI_SAMPLING_POINT_PHASE_1 == 1, "clock");
_Static_assert(ESP_INTR_CPU_AFFINITY_AUTO == 0 && ESP_INTR_CPU_AFFINITY_1 == 2 && ESP_INTR_CPU_AFFINITY_TO_CORE_ID(ESP_INTR_CPU_AFFINITY_1) == 1 && ESP_INTR_FLAG_INTRDISABLED == 2048, "interrupt");
_Static_assert(SPI_LL_DMA_MAX_BIT_LEN == 1 << 24 && SPI_LL_CPU_MAX_BIT_LEN == 512 && SOC_SPI_PERIPH_NUM == 3, "limits");
_Static_assert(SOC_DMA_LOW == 0x3ffae000 && SOC_DMA_HIGH == 0x40000000 && MALLOC_CAP_DMA == 8 && (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "memory");
_Static_assert(SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x30effffffULL && queueQUEUE_TYPE_BASE == 0 && queueSEND_TO_BACK == 0 && ESP_ERR_TIMEOUT == 0x107, "pads, queues and errors");
#if SOC_SPI_SCT_SUPPORTED || SOC_SPI_SUPPORT_OCT || SOC_SPI_SUPPORT_CLK_RC_FAST || SPI_LL_SUPPORT_CLK_SRC_PRE_DIV || SOC_CACHE_INTERNAL_MEM_VIA_L1CACHE || SOC_PERIPH_CLK_CTRL_SHARED || !SOC_SPI_HD_BOTH_INOUT_SUPPORTED || !SOC_SPI_AS_CS_SUPPORTED
#error "spi_master.blood leaves out what the ESP32 lacks: chained transactions, eight data lines, another clock and its divider, a cache over internal memory"
#endif
