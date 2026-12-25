/* The C types, registers and constants adc_dma.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/i2s_types.h"
#include "esp_private/adc_dma.h"
#include "esp_private/i2s_platform.h"
#include "hal/adc_hal.h"
#include "soc/i2s_periph.h"
#include "soc/i2s_reg.h"
#include "soc/i2s_struct.h"

_Static_assert(offsetof(adc_continuous_ctx_t, rx_eof_desc_addr) == 52 && offsetof(adc_continuous_ctx_t, adc_dma) == 124 && offsetof(adc_continuous_ctx_t, adc_intr_func) == 132, "adc_continuous_ctx_t");
_Static_assert(sizeof(adc_dma_t) == 8 && offsetof(adc_dma_t, adc_i2s_dev) == 0 && offsetof(adc_dma_t, dma_intr_hdl) == 4, "adc_dma_t");
_Static_assert(ADC_HAL_DMA_I2S_HOST == 0 && I2S_CTLR_HP == 0 && offsetof(i2s_signal_conn_t, irq) == 12 && sizeof(i2s_periph_signal[0].irq) == 1, "I2S0");
_Static_assert(DR_REG_I2S_BASE == 0x3ff4f000 && offsetof(i2s_dev_t, int_st) == 0x10 && offsetof(i2s_dev_t, int_ena) == 0x14 && offsetof(i2s_dev_t, int_clr) == 0x18, "interrupt registers");
_Static_assert(offsetof(i2s_dev_t, fifo_conf) == 0x20 && offsetof(i2s_dev_t, in_link) == 0x34 && offsetof(i2s_dev_t, in_eof_des_addr) == 0x3c && offsetof(i2s_dev_t, lc_conf) == 0x60, "DMA registers");
_Static_assert(I2S_IN_SUC_EOF_INT_ST == BIT(9) && I2S_DSCR_EN == BIT(12) && I2S_IN_RST == BIT(0), "bits");
_Static_assert(I2S_INLINK_ADDR == 0xfffff && I2S_INLINK_STOP == BIT(28) && I2S_INLINK_START == BIT(29) && ESP_INTR_FLAG_IRAM == 1024, "link and flags");
