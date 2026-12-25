/* What system_internal.blood spells out, checked by the compiler that builds IDF. */
#include "hal/wdt_hal.h"
#include "soc/dport_reg.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"
#include "soc/soc_caps.h"
#include "soc/timer_group_reg.h"
#include "xt_instr_macros.h"
#include "xtensa/corebits.h"

_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_CORE_RST_EN_REG == 0x3ff000d0, "registers");
_Static_assert(DPORT_PERI_RST_EN_REG == 0x3ff00020 && DPORT_APPCPU_CTRL_D_REG == 0x3ff00038, "registers");
_Static_assert((DPORT_WIFIBB_RST | DPORT_FE_RST | DPORT_WIFIMAC_RST | DPORT_BTBB_RST | DPORT_BTMAC_RST | DPORT_SDIO_RST | DPORT_SDIO_HOST_RST | DPORT_EMAC_RST
                | DPORT_MACPWR_RST | DPORT_RW_BTMAC_RST | DPORT_RW_BTLP_RST) == 0x7ff, "the radio's resets");
_Static_assert((DPORT_TIMERS_RST | DPORT_SPI01_RST | DPORT_SPI2_RST | DPORT_SPI3_RST | DPORT_SPI_DMA_RST | DPORT_UART_RST | DPORT_UART1_RST | DPORT_UART2_RST
                | DPORT_UART_MEM_RST | DPORT_PWM0_RST | DPORT_PWM1_RST) == 0x1d30067, "the peripherals'");
_Static_assert((DPORT_PERI_EN_AES | DPORT_PERI_EN_RSA | DPORT_PERI_EN_SHA | DPORT_PERI_EN_DIGITAL_SIGNATURE) == 0x17, "the cryptography's");
_Static_assert(SOC_UART_HP_NUM == 3 && DPORT_UART_RST == 1 << 2 && DPORT_UART1_RST == 1 << 5 && DPORT_UART2_RST == 1 << 23, "UARTs");
_Static_assert(DPORT_UART_CLK_EN == 1 << 2 && DPORT_UART1_CLK_EN == 1 << 5 && DPORT_UART2_CLK_EN == 1 << 23, "UARTs");
_Static_assert(GPIO_FUNC0_IN_SEL_CFG_REG == 0x3ff44130 && GPIO_FUNC5_IN_SEL_CFG_REG == 0x3ff44130 + 20, "the flash's signals");
_Static_assert(sizeof(wdt_hal_context_t) == 8 && WDT_RWDT == 0 && WDT_MWDT0 == 1 && WDT_MWDT1 == 2, "watchdogs");
_Static_assert(REG_TIMG_BASE(0) == 0x3ff5f000 && REG_TIMG_BASE(1) == 0x3ff60000, "their registers");
_Static_assert(WDT_STAGE0 == 0 && WDT_STAGE1 == 1 && WDT_STAGE_ACTION_RESET_SYSTEM == 3 && WDT_STAGE_ACTION_RESET_RTC == 4, "their stages");
_Static_assert(SOC_DRAM_LOW + (SOC_DRAM_HIGH - SOC_DRAM_LOW) / 2 == 0x3ffd7000 && SAVE_AREA_OFFSET == 48 && BASE_AREA_SP_OFFSET == 12, "the stack");
_Static_assert(PS_WOE_MASK == 1 << 18 && PS_OWB_MASK == 0xf00 && PS_CALLINC_MASK == 3 << 16, "the windows' bits");
