/* What rtc_init.blood spells out, checked by the compiler that builds IDF. */
#include "soc/dport_reg.h"
#include "soc/efuse_reg.h"
#include "soc/gpio_reg.h"
#include "soc/rtc.h"
#include "soc/rtc_cntl_reg.h"

#define U(x) ((unsigned)(x))
_Static_assert(RTC_CNTL_OPTIONS0_REG == 0x3ff48000 && RTC_CNTL_TIMER1_REG == 0x3ff4801c && RTC_CNTL_ANA_CONF_REG == 0x3ff48030, "registers");
_Static_assert(RTC_CNTL_INT_ENA_REG == 0x3ff4803c && RTC_CNTL_INT_CLR_REG == 0x3ff48048 && RTC_CNTL_CLK_CONF_REG == 0x3ff48070, "registers");
_Static_assert(RTC_CNTL_SDIO_CONF_REG == 0x3ff48074 && RTC_CNTL_BIAS_CONF_REG == 0x3ff48078 && RTC_CNTL_REG == 0x3ff4807c, "registers");
_Static_assert(RTC_CNTL_PWC_REG == 0x3ff48080 && RTC_CNTL_DIG_PWC_REG == 0x3ff48084 && RTC_CNTL_DIG_ISO_REG == 0x3ff48088, "registers");
_Static_assert(RTC_CNTL_WIFI_FORCE_PD == 1 << 17 && RTC_CNTL_WIFI_FORCE_ISO == 1 << 28, "the modem");
_Static_assert(U(RTC_CNTL_PVTMON_PU | RTC_CNTL_TXRF_I2C_PU | RTC_CNTL_RFRX_PBUS_PU | RTC_CNTL_CKGEN_I2C_PU | RTC_CNTL_PLL_I2C_PU) == 0xdc000000, "analog power");
_Static_assert(RTC_CNTL_PLL_BUF_WAIT_S == 24 && RTC_CNTL_PLL_BUF_WAIT_V == 0xff && RTC_CNTL_XTL_BUF_WAIT_S == 14 && RTC_CNTL_XTL_BUF_WAIT_V == 0x3ff, "waits");
_Static_assert(RTC_CNTL_CK8M_WAIT_S == 6 && RTC_CNTL_CK8M_WAIT_V == 0xff, "waits");
_Static_assert(RTC_CNTL_DBG_ATTEN_S == 24 && RTC_CNTL_DBG_ATTEN_V == 3 && RTC_CNTL_DBG_ATTEN_DEFAULT == 3, "bias");
_Static_assert((RTC_CNTL_DEC_HEARTBEAT_WIDTH | RTC_CNTL_INC_HEARTBEAT_PERIOD) == 0x60000000, "bias");
_Static_assert(RTC_CNTL_DBIAS_WAK_S == 25 && RTC_CNTL_DBIAS_WAK_V == 7 && RTC_CNTL_DBIAS_SLP_S == 22 && RTC_CNTL_DBIAS_SLP_V == 7 && RTC_CNTL_DBIAS_1V10 == 4, "voltages");
_Static_assert(DPORT_PRO_CACHE_CTRL1_REG == 0x3ff00044 && DPORT_APP_CACHE_CTRL1_REG == 0x3ff0005c && DPORT_PRO_CMMU_FORCE_ON == 1 << 11 && DPORT_APP_CMMU_FORCE_ON == 1 << 11, "the MMUs");
_Static_assert(DPORT_ROM_FO_CTRL_REG == 0x3ff00094 && DPORT_SHARE_ROM_FO == 0x3f && DPORT_SHARE_ROM_FO_S == 2 && DPORT_APP_ROM_FO == 2 && DPORT_PRO_ROM_FO == 1, "the ROMs");
_Static_assert(DPORT_SRAM_FO_CTRL_0_REG == 0x3ff000a0 && U(DPORT_SRAM_FO_0) == 0xffffffff && DPORT_SRAM_FO_CTRL_1_REG == 0x3ff000a4 && DPORT_SRAM_FO_1 == 1, "the SRAMs");
_Static_assert(DPORT_TAG_FO_CTRL_REG == 0x3ff000ac && DPORT_APP_CACHE_TAG_FORCE_ON == 1 << 8 && DPORT_PRO_CACHE_TAG_FORCE_ON == 1, "the cache tags");
_Static_assert(RTC_CNTL_CK8M_FORCE_PU == 1 << 26 && RTC_CNTL_XTL_FORCE_PU == 1 << 13 && RTC_CNTL_BIAS_CORE_FORCE_PU == 1 << 22 && RTC_CNTL_BIAS_I2C_FORCE_PU == 1 << 19, "options");
_Static_assert(RTC_CNTL_BIAS_FORCE_NOSLEEP == 1 << 16 && RTC_CNTL_BIAS_CORE_FOLW_8M == 1 << 20 && RTC_CNTL_BIAS_I2C_FOLW_8M == 1 << 17 && RTC_CNTL_BIAS_SLEEP_FOLW_8M == 1 << 14, "options");
_Static_assert(RTC_CNTL_PLLA_FORCE_PU == 1 << 24 && RTC_CNTL_PLLA_FORCE_PD == 1 << 23 && RTC_CNTL_BBPLL_FORCE_PU == 1 << 11 && RTC_CNTL_BBPLL_I2C_FORCE_PU == 1 << 9, "PLLs");
_Static_assert(U(RTC_CNTL_FORCE_PU) == 1u << 31 && RTC_CNTL_DBOOST_FORCE_PU == 1 << 29 && RTC_CNTL_DBOOST_FORCE_PD == 1 << 28, "the RTC's regulator");
_Static_assert(RTC_CNTL_LSLP_MEM_FORCE_PU == 1 << 4 && RTC_CNTL_DG_WRAP_FORCE_PU == 1 << 20 && RTC_CNTL_WIFI_FORCE_PU == 1 << 18 && RTC_CNTL_CPU_ROM_RAM_FORCE_PU == 0x15540, "digital power");
_Static_assert(RTC_CNTL_MEM_FORCE_PU == 0x12000 && RTC_CNTL_PWC_FORCE_PU == 1 << 19 && RTC_CNTL_MEM_FORCE_NOISO == 5 && RTC_CNTL_FORCE_NOISO == 1 << 5, "the RTC's own");
_Static_assert(U(RTC_CNTL_DG_WRAP_FORCE_NOISO) == 1u << 31 && RTC_CNTL_WIFI_FORCE_NOISO == 1 << 29 && RTC_CNTL_CPU_ROM_RAM_FORCE_NOISO == 0xaaa0000, "isolation");
_Static_assert(RTC_CNTL_DG_PAD_FORCE_UNHOLD == 1 << 14 && RTC_CNTL_DG_PAD_FORCE_NOISO == 1 << 12, "isolation");
_Static_assert(RTC_CNTL_DREFH_SDIO_S == 29 && RTC_CNTL_DREFM_SDIO_S == 27 && RTC_CNTL_DREFL_SDIO_S == 25 && RTC_CNTL_SDIO_FORCE == 1 << 22, "the flash's supply");
_Static_assert(U(RTC_CNTL_DREFH_SDIO_M) == 3u << 29 && RTC_CNTL_DREFM_SDIO_M == 3 << 27 && RTC_CNTL_DREFL_SDIO_M == 3 << 25, "the flash's supply");
_Static_assert(RTC_CNTL_XPD_SDIO_REG_S == 31 && RTC_CNTL_SDIO_TIEH_S == 23 && RTC_CNTL_SDIO_PD_EN == 1 << 21 && RTC_VDDSDIO_TIEH_1_8V == 0 && RTC_VDDSDIO_TIEH_3_3V == 1, "the flash's supply");
_Static_assert(EFUSE_BLK0_RDATA3_REG == 0x3ff5a00c && EFUSE_RD_BLK3_PART_RESERVE_S == 14 && EFUSE_BLK0_RDATA4_REG == 0x3ff5a010 && GPIO_STRAP_REG == 0x3ff44038, "eFuses and straps");
_Static_assert(EFUSE_RD_XPD_SDIO_FORCE_S == 16 && EFUSE_RD_XPD_SDIO_REG_S == 14 && EFUSE_RD_XPD_SDIO_TIEH_S == 15, "eFuses");
_Static_assert(sizeof(rtc_config_t) == 4 && sizeof(rtc_vddsdio_config_t) == 4, "both structs are a word");
/* Their bits, as gcc lays them out. */
#define BITS(type, ...) ((union { type s; unsigned w; }){.s = {__VA_ARGS__}}.w)
void blood_rtc_init_layout(void)
{
    extern void blood_rtc_init_layout_is_wrong(void);
    if (BITS(rtc_config_t, .ck8m_wait = 0x12, .xtal_wait = 0x34, .pll_wait = 0x56) != 0x563412 || BITS(rtc_config_t, .clkctl_init = 1) != 1 << 24
            || BITS(rtc_config_t, .pwrctl_init = 1) != 1 << 25 || BITS(rtc_config_t, .rtc_dboost_fpd = 1) != 1 << 26
            || BITS(rtc_vddsdio_config_t, .force = 1) != 1 || BITS(rtc_vddsdio_config_t, .enable = 1) != 2 || BITS(rtc_vddsdio_config_t, .tieh = 1) != 4
            || BITS(rtc_vddsdio_config_t, .drefh = 3) != 3 << 3 || BITS(rtc_vddsdio_config_t, .drefm = 3) != 3 << 5 || BITS(rtc_vddsdio_config_t, .drefl = 3) != 3 << 7) {
        blood_rtc_init_layout_is_wrong();
    }
}
