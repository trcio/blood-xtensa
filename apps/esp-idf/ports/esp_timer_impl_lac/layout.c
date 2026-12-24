/* The registers and constants esp_timer_impl_lac.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "sdkconfig.h"
#include "esp_err.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "esp_private/periph_ctrl.h"
#include "esp_private/systimer.h"
#include "freertos/FreeRTOS.h"
#include "hal/timer_ll.h"
#include "soc/dport_reg.h"
#include "soc/interrupts.h"
#include "soc/periph_defs.h"
#include "soc/rtc.h"
#include "soc/soc.h"
#include "soc/timer_group_reg.h"

_Static_assert(LACT_MODULE == 0 && LACT_TICKS_PER_US == 2, "the timer");
#define AT(reg, offset) _Static_assert(reg(0) == 0x3FF5F000 + (offset), #reg)
AT(TIMG_LACTCONFIG_REG, 0x70); AT(TIMG_LACTRTC_REG, 0x74); AT(TIMG_LACTLO_REG, 0x78); AT(TIMG_LACTHI_REG, 0x7C); AT(TIMG_LACTUPDATE_REG, 0x80);
AT(TIMG_LACTALARMLO_REG, 0x84); AT(TIMG_LACTALARMHI_REG, 0x88); AT(TIMG_LACTLOADLO_REG, 0x8C); AT(TIMG_LACTLOADHI_REG, 0x90); AT(TIMG_LACTLOAD_REG, 0x94);
AT(TIMG_INT_ENA_TIMERS_REG, 0x98); AT(TIMG_INT_ST_TIMERS_REG, 0xA0); AT(TIMG_INT_CLR_TIMERS_REG, 0xA4); AT(TIMG_WDTCONFIG0_REG, 0x48);
_Static_assert(offsetof(timg_dev_t, lactconfig) == 0x70 && offsetof(timg_dev_t, wdtconfig0) == 0x48, "timg_dev_t");
_Static_assert(TIMG_LACT_EN == 1u << 31 && TIMG_LACT_INCREASE == 1 << 30 && TIMG_LACT_LEVEL_INT_EN == 1 << 11 && TIMG_LACT_ALARM_EN == 1 << 10, "switches");
_Static_assert(TIMG_LACT_DIVIDER_S == 13 && TIMG_LACT_DIVIDER_V == 0xFFFF && TIMG_LACT_RTC_STEP_LEN_S == 6 && TIMG_LACT_RTC_STEP_LEN_V == 0x3FFFFFF, "fields");
_Static_assert(TIMG_LACT_INT_ENA == 8 && TIMG_LACT_INT_ST_S == 3 && TIMG_LACT_INT_ST_V == 1 && TIMG_LACT_INT_CLR == 8, "interrupt bits");
_Static_assert(TIMG_WDT_FLASHBOOT_MOD_EN == 1 << 14, "the watchdog's flash boot mode");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3FF000C0 && DPORT_PERIP_RST_EN_REG == 0x3FF000C4 && DPORT_TIMERGROUP_CLK_EN == 1 << 13 && DPORT_TIMERGROUP_RST == 1 << 13, "clock and reset");
_Static_assert(APB_CLK_FREQ == 80000000 && MHZ == 1000000, "clocks");
_Static_assert(ETS_TG0_LACT_LEVEL_INTR_SOURCE == 17 && PERIPH_TIMG0_MODULE == 8, "sources");
_Static_assert(ESP_INTR_FLAG_INTRDISABLED == 1 << 11 && ESP_INTR_FLAG_IRAM == 1 << 10 && ESP_INTR_FLAG_LEVELMASK == 0xFE, "interrupt flags");
_Static_assert(sizeof(intr_handle_t) == 4 && sizeof(esp_log_level_t) == 4 && CONFIG_FREERTOS_NUMBER_OF_CORES <= 2, "sizes");
#ifndef SOC_DPORT_WORKAROUND
#error "esp_timer_impl_lac.blood reads DPORT registers the way this workaround asks for"
#endif
