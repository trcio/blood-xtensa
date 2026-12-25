/* The C types, registers and constants dac_dma.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "../dac_priv_dma.h"
#include "esp_private/i2s_platform.h"
#include "hal/clk_tree_ll.h"
#include "hal/i2s_hal.h"
#include "hal/i2s_ll.h"
#include "soc/i2s_periph.h"
#include "soc/i2s_reg.h"
#include "soc/i2s_struct.h"

#define REG(field, offset) _Static_assert(offsetof(i2s_dev_t, field) == (offset), #field)
REG(conf, 0x08); REG(int_st, 0x10); REG(int_ena, 0x14); REG(int_clr, 0x18); REG(fifo_conf, 0x20); REG(conf_chan, 0x2c); REG(out_link, 0x30);
REG(out_eof_des_addr, 0x38); REG(lc_conf, 0x60); REG(conf2, 0xa8); REG(clkm_conf, 0xac); REG(sample_rate_conf, 0xb0);
_Static_assert(DR_REG_I2S_BASE == 0x3ff4f000 && I2S_CTLR_HP == 0 && offsetof(i2s_signal_conn_t, irq) == 12 && sizeof(i2s_periph_signal[0].irq) == 1, "I2S0");
_Static_assert(I2S_TX_RESET == BIT(0) && I2S_TX_FIFO_RESET == BIT(2) && I2S_TX_START == BIT(4) && I2S_TX_SLAVE_MOD == BIT(6) && I2S_TX_RIGHT_FIRST == BIT(8), "conf");
_Static_assert(I2S_TX_MSB_SHIFT == BIT(10) && I2S_TX_SHORT_SYNC == BIT(12) && I2S_TX_MSB_RIGHT == BIT(16), "conf");
_Static_assert(I2S_LL_EVENT_TX_EOF == BIT(12) && I2S_LL_EVENT_TX_TEOF == BIT(16) && I2S_OUT_EOF_INT_ENA == BIT(12), "events");
_Static_assert(I2S_DSCR_EN == BIT(12) && I2S_TX_FIFO_MOD_S == 13 && I2S_TX_FIFO_MOD_V == 7 && I2S_TX_FIFO_MOD_FORCE_EN == BIT(19) && I2S_TX_CHAN_MOD_S == 0 && I2S_TX_CHAN_MOD_V == 7, "FIFO");
_Static_assert(I2S_OUTLINK_ADDR == 0xfffff && I2S_OUTLINK_STOP == BIT(28) && I2S_OUTLINK_START == BIT(29), "link");
_Static_assert(I2S_OUT_RST == BIT(1) && I2S_OUT_AUTO_WRBACK == BIT(6) && I2S_OUT_EOF_MODE == BIT(8) && I2S_CAMERA_EN == BIT(0) && I2S_LCD_EN == BIT(5), "DMA");
_Static_assert(I2S_CLKA_ENA == BIT(21) && I2S_CLKM_DIV_NUM_S == 0 && I2S_CLKM_DIV_NUM_V == 255 && I2S_CLKM_DIV_B_S == 8 && I2S_CLKM_DIV_B_V == 63 && I2S_CLKM_DIV_A_S == 14 && I2S_CLKM_DIV_A_V == 63, "clock");
_Static_assert(I2S_TX_BCK_DIV_NUM_S == 0 && I2S_TX_BCK_DIV_NUM_V == 63 && I2S_TX_BITS_MOD_S == 12 && I2S_TX_BITS_MOD_V == 63, "rate");
_Static_assert(I2S_LL_AD_BCK_FACTOR == 2 && CLK_LL_APLL_MIN_HZ == 5303031 && DAC_DMA_EOF_INTR == 1 && DAC_DMA_TEOF_INTR == 2, "constants");
_Static_assert(sizeof(hal_utils_clk_div_t) == 12 && offsetof(hal_utils_clk_div_t, integer) == 0 && offsetof(hal_utils_clk_div_t, denominator) == 4 && offsetof(hal_utils_clk_div_t, numerator) == 8, "hal_utils_clk_div_t");
