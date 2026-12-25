/* The C types, registers and constants spi_common.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/gpio.h"
#include "driver/spi_common.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_pm.h"
#include "esp_private/spi_common_internal.h"
#include "esp_private/spi_share_hw_ctrl.h"
#include "soc/dport_reg.h"
#include "soc/gpio_reg.h"
#include "soc/io_mux_reg.h"
#include "soc/spi_periph.h"

#define BUS(field, offset) _Static_assert(offsetof(spi_bus_config_t, field) == (offset), "spi_bus_config_t." #field)
BUS(mosi_io_num, 0); BUS(miso_io_num, 4); BUS(sclk_io_num, 8); BUS(quadwp_io_num, 12); BUS(quadhd_io_num, 16);
BUS(data_io_default_level, 36); BUS(max_transfer_sz, 40); BUS(flags, 44); BUS(intr_flags, 52);
#ifdef CONFIG_PM_ENABLE
_Static_assert(offsetof(spi_bus_attr_t, pm_lock) == 76 && sizeof(spi_bus_attr_t) == 80, "spi_bus_attr_t");
#else
_Static_assert(sizeof(spi_bus_attr_t) == 76, "spi_bus_attr_t");
#endif
#define ATTR(field, offset) _Static_assert(offsetof(spi_bus_attr_t, field) == (offset), "spi_bus_attr_t." #field)
ATTR(bus_cfg, 0); ATTR(flags, 56); ATTR(max_transfer_sz, 60); ATTR(dma_enabled, 64); ATTR(internal_mem_align_size, 68); ATTR(lock, 72);
_Static_assert(sizeof(spi_bus_config_t) == 56, "spi_bus_config_t");
#define DMA(field, offset) _Static_assert(offsetof(spi_dma_ctx_t, field) == (offset), "spi_dma_ctx_t." #field)
DMA(tx_dma_chan.host_id, 0); DMA(tx_dma_chan.dir, 4); DMA(tx_dma_chan.chan_id, 8); DMA(rx_dma_chan.host_id, 12); DMA(rx_dma_chan.dir, 16); DMA(rx_dma_chan.chan_id, 20);
DMA(dma_desc_num, 24); DMA(dmadesc_tx, 28); DMA(dmadesc_rx, 32);
_Static_assert(sizeof(spi_dma_ctx_t) == 36 && DMA_CHANNEL_DIRECTION_TX == 0 && DMA_CHANNEL_DIRECTION_RX == 1, "spi_dma_ctx_t");
_Static_assert(sizeof(spi_dma_desc_t) == 12 && offsetof(spi_dma_desc_t, buffer) == 4 && offsetof(spi_dma_desc_t, next) == 8 && DMA_DESC_MEM_ALIGN_SIZE == 4, "spi_dma_desc_t");
_Static_assert(DMA_DESCRIPTOR_BUFFER_MAX_SIZE_4B_ALIGNED == 4092 && DMA_DESCRIPTOR_BUFFER_OWNER_DMA == 1, "spi_dma_desc_t");
#define SIGNAL(field, offset) _Static_assert(offsetof(spi_signal_conn_t, field) == (offset), "spi_signal_conn_t." #field)
SIGNAL(spid_out, 2); SIGNAL(spiq_out, 3); SIGNAL(spiclk_out, 0); SIGNAL(spiwp_out, 4); SIGNAL(spihd_out, 5);
SIGNAL(spid_in, 6); SIGNAL(spiq_in, 7); SIGNAL(spiclk_in, 1); SIGNAL(spiwp_in, 8); SIGNAL(spihd_in, 9);
SIGNAL(spid_iomux_pin, 17); SIGNAL(spiq_iomux_pin, 18); SIGNAL(spiclk_iomux_pin, 16); SIGNAL(spiwp_iomux_pin, 19); SIGNAL(spihd_iomux_pin, 20);
SIGNAL(spics_out, 10); SIGNAL(spics_in, 13); SIGNAL(spics0_iomux_pin, 21); SIGNAL(irq, 22); SIGNAL(irq_dma, 23); SIGNAL(func, 24);
_Static_assert(sizeof(spi_signal_conn_t) == 32 && SOC_SPI_PERIPH_NUM == 3 && SOC_SPI_DMA_CHAN_NUM == 2 && SOC_SPI_MAXIMUM_BUFFER_SIZE == 64, "hosts");
_Static_assert(SOC_SPI_PERIPH_CS_NUM(0) == 3 && SOC_SPI_PERIPH_CS_NUM(1) == 3 && SOC_SPI_PERIPH_CS_NUM(2) == 3 && sizeof(spi_bus_lock_config_t) == 8 && offsetof(spi_bus_lock_config_t, cs_num) == 4, "CS lines");
_Static_assert(SPICOMMON_BUSFLAG_MASTER == 1 && SPICOMMON_BUSFLAG_IOMUX_PINS == 2 && SPICOMMON_BUSFLAG_GPIO_PINS == 4 && SPICOMMON_BUSFLAG_SCLK == 8 && SPICOMMON_BUSFLAG_MISO == 16, "flags");
_Static_assert(SPICOMMON_BUSFLAG_MOSI == 32 && SPICOMMON_BUSFLAG_DUAL == 64 && SPICOMMON_BUSFLAG_WPHD == 128 && SPICOMMON_BUSFLAG_SLP_ALLOW_PD == 512, "flags");
_Static_assert(SPI_DMA_DISABLED == 0 && SPI_DMA_CH1 == 1 && SPI_DMA_CH2 == 2 && SPI_DMA_CH_AUTO == 3, "DMA channels");
_Static_assert((ESP_INTR_FLAG_HIGH | ESP_INTR_FLAG_EDGE | ESP_INTR_FLAG_INTRDISABLED) == (0xf0 | 1 << 9 | 1 << 11) && ESP_INTR_FLAG_IRAM == 1024, "interrupt flags");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_SPI_DMA_CLK_EN == BIT(22) && DPORT_SPI_DMA_RST == BIT(22) && DPORT_SPI_DMA_CHAN_SEL_REG == 0x3ff005a8, "DMA registers");
_Static_assert(GPIO_FUNC0_IN_SEL_CFG_REG == 0x3ff44130 && GPIO_SIG0_IN_SEL == BIT(7) && PIN_FUNC_GPIO == 2 && GPIO_MODE_INPUT == 1 && GPIO_MODE_INPUT_OUTPUT == 3, "pads");
_Static_assert(SOC_GPIO_VALID_GPIO_MASK == 0xff0effffffULL && SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x30effffffULL, "pads");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) == 0x808 && (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000 && MALLOC_CAP_SPIRAM == 1024 && ESP_PM_APB_FREQ_MAX == 1, "heap and power");
#if SOC_SPI_SUPPORT_OCT || SOC_SPI_SUPPORT_SLEEP_RETENTION || SOC_GDMA_SUPPORTED || SPI_LL_DMA_SHARED || SOC_RCC_IS_INDEPENDENT || SOC_NON_CACHEABLE_OFFSET
#error "spi_common.blood leaves out what the ESP32 lacks: eight data lines, register backup for light sleep, the general DMA"
#endif
