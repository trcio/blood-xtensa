/* The C types, registers and constants gpio.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "soc/soc.h"
#include "soc/gpio_periph.h"
#include "soc/gpio_reg.h"
#include "soc/gpio_struct.h"
#include "soc/io_mux_reg.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/rtc_io_reg.h"
#include "soc/rtc_io_periph.h"
#include "soc/interrupts.h"
#include "driver/gpio.h"
#include "hal/gpio_hal.h"
#include "esp_intr_alloc.h"
#include "esp_heap_caps.h"

#define AT(field, offset) _Static_assert(offsetof(gpio_dev_t, field) == (offset), #field)
AT(out_w1ts, 0x08); AT(out_w1tc, 0x0c); AT(out1_w1ts, 0x14); AT(out1_w1tc, 0x18);
AT(enable, 0x20); AT(enable_w1ts, 0x24); AT(enable_w1tc, 0x28); AT(enable1, 0x2c); AT(enable1_w1ts, 0x30); AT(enable1_w1tc, 0x34);
AT(in, 0x3c); AT(in1, 0x40); AT(status_w1tc, 0x4c); AT(status1_w1tc, 0x58);
AT(acpu_int, 0x60); AT(pcpu_int, 0x68); AT(acpu_int1, 0x74); AT(pcpu_int1, 0x7c);
AT(pin, 0x88); AT(func_in_sel_cfg, 0x130); AT(func_out_sel_cfg, 0x530);
_Static_assert(DR_REG_GPIO_BASE == 0x3ff44000 && DR_REG_IO_MUX_BASE == 0x3ff49000, "bases");
_Static_assert(GPIO_FUNC0_OUT_SEL_CFG_REG == 0x3ff44530 && SIG_GPIO_OUT_IDX == 256, "output matrix");
_Static_assert(SLP_OE == 1 && SLP_SEL == 2 && SLP_PD == 4 && SLP_PU == 8 && SLP_IE == 16, "sleep bits");
_Static_assert(FUN_PD == 128 && FUN_PU == 256 && FUN_IE == 512 && FUN_DRV_S == 10 && FUN_DRV_V == 3 && MCU_SEL_S == 12 && MCU_SEL_V == 7, "pad bits");
_Static_assert(RTC_CNTL_DIG_ISO_REG == 0x3ff48088 && RTC_CNTL_DG_PAD_FORCE_UNHOLD == BIT(14) && RTC_CNTL_DG_PAD_AUTOHOLD_EN_M == BIT(11), "hold in deep sleep");
_Static_assert(RTC_IO_DIG_PAD_HOLD_REG == 0x3ff48474, "hold");
_Static_assert(sizeof(gpio_config_t) == 24 && offsetof(gpio_config_t, mode) == 8 && offsetof(gpio_config_t, intr_type) == 20, "gpio_config_t");
_Static_assert(sizeof(gpio_hal_context_t) == 4 && offsetof(gpio_hal_context_t, dev) == 0, "gpio_hal_context_t");
_Static_assert(sizeof(rtc_io_desc_t) == 56 && offsetof(rtc_io_desc_t, pullup) == 16 && offsetof(rtc_io_desc_t, drv_v) == 44, "rtc_io_desc_t");
_Static_assert(SOC_GPIO_VALID_GPIO_MASK == 0xFF0EFFFFFFULL && SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x030EFFFFFFULL && GPIO_PIN_COUNT == 40 && GPIO_NUM_MAX == 40, "pins");
_Static_assert(ETS_GPIO_INTR_SOURCE == 22 && ESP_INTR_FLAG_IRAM == 1024 && MALLOC_CAP_INTERNAL == 2048 && MALLOC_CAP_DEFAULT == 4096, "interrupt and heap");
/* What a volatile bitfield write does to its word: gcc lays these out from the low bit up. */
_Static_assert(SOC_GPIO_SUPPORT_HOLD_IO_IN_DSLP && SOC_RTCIO_WAKE_SUPPORTED && SOC_RTCIO_HOLD_SUPPORTED && SOC_RTCIO_INPUT_OUTPUT_SUPPORTED, "features");

/* Bitfield positions have no offsetof: one value per field, as the driver would write it. */
static const union { typeof(((gpio_dev_t *)0)->pin[0]) f; uint32_t v; }
    s_pin __attribute__((unused)) = { .f = { .pad_driver = 1, .int_type = 7, .wakeup_enable = 1, .int_ena = 31 } };
