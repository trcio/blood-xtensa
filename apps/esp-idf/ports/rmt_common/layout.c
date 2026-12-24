/* The C types, registers and constants rmt_common.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "src/rmt_private.h"
#include "hal/rmt_ll.h"
#include "soc/dport_reg.h"
#include "soc/rmt_reg.h"

#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
#define GROUP(field, offset) _Static_assert(offsetof(rmt_group_t, field) == (offset), "rmt_group_t." #field)
GROUP(group_id, 0); GROUP(spinlock, 4); GROUP(hal, 12); GROUP(clk_src, 16); GROUP(resolution_hz, 20); GROUP(occupy_mask, 24); GROUP(intr_priority, 96);
_Static_assert(sizeof(rmt_group_t) == 100 && sizeof(rmt_hal_context_t) == 4, "rmt_group_t");
#define CHANNEL(field, offset) _Static_assert(offsetof(rmt_channel_t, field) == (offset), "rmt_channel_t." #field)
CHANNEL(channel_id, 0); CHANNEL(group, 16); CHANNEL(resolution_hz, 28); CHANNEL(direction, 40); CHANNEL(pm_lock, 52);
CHANNEL(del, 56 + NAME); CHANNEL(set_carrier_action, 60 + NAME); CHANNEL(enable, 64 + NAME); CHANNEL(disable, 68 + NAME);
#ifdef CONFIG_PM_ENABLE
CHANNEL(pm_lock_name, 56);
#endif
_Static_assert(RMT_CHANNEL_DIRECTION_TX == 0 && RMT_GROUP_INTR_PRIORITY_UNINITIALIZED == -1 && SOC_RMT_GROUPS == 1 && SOC_RMT_CHANNELS_PER_GROUP == 8, "driver");
_Static_assert(RMT_ALLOW_INTR_PRIORITY_MASK == 14 && ESP_INTR_FLAG_SHARED == 256 && ESP_INTR_FLAG_IRAM == 1024, "interrupt flags");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
_Static_assert(RMT_CH0CONF0_REG == 0x3ff56020 && RMT_CH1CONF0_REG == 0x3ff56028 && RMT_CH0CONF1_REG == 0x3ff56024, "registers");
_Static_assert(RMT_DIV_CNT_CH0_M == 0xff && RMT_REF_ALWAYS_ON_CH0 == BIT(17), "bits");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_RMT_CLK_EN == 512 && DPORT_RMT_RST == 512, "clock");
_Static_assert(RMT_CLK_SRC_APB == 4 && RMT_CLK_SRC_REF_TICK == 11, "clock sources");
_Static_assert(ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0 && ESP_PM_CPU_FREQ_MAX == 0 && ESP_PM_APB_FREQ_MAX == 1, "clock tree and power");
#if SOC_PERIPH_CLK_CTRL_SHARED || SOC_RCC_IS_INDEPENDENT || RMT_USE_RETENTION_LINK || SOC_RMT_SUPPORT_RC_FAST || SOC_RMT_SUPPORT_DMA || !SOC_RMT_CHANNEL_CLK_INDEPENDENT
#error "rmt_common.blood leaves out what the ESP32 lacks: register backup for light sleep, the RC_FAST clock, DMA, a clock shared by the group and another place for clock switches"
#endif
