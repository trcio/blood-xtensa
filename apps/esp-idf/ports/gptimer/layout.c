/* The C types and registers gptimer.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/gptimer.h"
#include "src/gptimer_priv.h"
#include "esp_memory_utils.h"
#include "soc/timer_group_reg.h"

#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
#define AT(field, offset) _Static_assert(offsetof(gptimer_t, field) == (offset), #field)
AT(group, 0); AT(timer_id, 4); AT(resolution_hz, 8); AT(reload_count, 16); AT(alarm_count, 24); AT(direction, 32); AT(hal, 36);
AT(fsm, 44); AT(intr_priority, 48); AT(intr, 52); AT(spinlock, 56); AT(on_alarm, 64); AT(user_ctx, 68); AT(clk_src, 72);
AT(pm_lock, 76); AT(flags, 80 + NAME);
_Static_assert(sizeof(gptimer_t) == 88 + NAME && sizeof(timer_hal_context_t) == 8 && offsetof(timer_hal_context_t, timer_id) == 4, "gptimer_t");
_Static_assert(sizeof(gptimer_group_t) == 20 && offsetof(gptimer_group_t, spinlock) == 4 && offsetof(gptimer_group_t, timers) == 12, "gptimer_group_t");
_Static_assert(sizeof(gptimer_config_t) == 20 && offsetof(gptimer_config_t, flags) == 16, "gptimer_config_t");
_Static_assert(sizeof(gptimer_alarm_config_t) == 24 && offsetof(gptimer_alarm_config_t, flags) == 16, "gptimer_alarm_config_t");
_Static_assert(sizeof(gptimer_alarm_event_data_t) == 16 && offsetof(gptimer_alarm_event_data_t, count_value) == 0, "gptimer_alarm_event_data_t");
_Static_assert(offsetof(timg_dev_t, hw_timer[1]) == 0x24 && offsetof(timg_dev_t, hw_timer[0].alarmlo) == 0x10 && offsetof(timg_dev_t, hw_timer[0].loadlo) == 0x18, "timers");
_Static_assert(offsetof(timg_dev_t, int_ena_timers) == 0x98 && offsetof(timg_dev_t, int_st_timers) == 0xa0 && offsetof(timg_dev_t, int_clr_timers) == 0xa4, "interrupts");
_Static_assert(TIMG_T0_EN_S == 31 && TIMG_T0_INCREASE_S == 30 && TIMG_T0_AUTORELOAD_S == 29 && TIMG_T0_LEVEL_INT_EN_S == 11 && TIMG_T0_ALARM_EN_S == 10, "config bits");
_Static_assert(offsetof(timer_group_signal_conn_t, groups[0].timer_irq_id) == 4 && sizeof(timer_group_periph_signals.groups[0]) == 12, "signals");
_Static_assert(GPTIMER_FSM_INIT == 0 && GPTIMER_FSM_ENABLE == 1 && GPTIMER_FSM_ENABLE_WAIT == 2 && GPTIMER_FSM_RUN == 3 && GPTIMER_FSM_RUN_WAIT == 4, "states");
_Static_assert(SOC_IRAM_LOW == 0x40080000 && SOC_IRAM_HIGH == 0x400AA000 && SOC_MEM_INTERNAL_LOW == 0x3FF90000 && SOC_MEM_INTERNAL_HIGH == 0x400C2000, "memory");
_Static_assert(SOC_RTC_DATA_LOW == 0x50000000 && SOC_RTC_DATA_HIGH == 0x50002000 && SOC_RTC_DRAM_LOW == 0x3FF80000 && SOC_RTC_DRAM_HIGH == 0x3FF82000, "RTC memory");
_Static_assert(SOC_TIMER_GROUPS == 2 && SOC_TIMER_GROUP_TIMERS_PER_GROUP == 2, "features");
#ifdef SOC_TIMER_SUPPORT_SLEEP_RETENTION
#error "gptimer.blood leaves out the register backup for light sleep, which the ESP32 lacks"
#endif
_Static_assert(ESP_INTR_FLAG_INTRDISABLED == 2048 && ESP_INTR_FLAG_SHARED == 256 && GPTIMER_ALLOW_INTR_PRIORITY_MASK == 14, "interrupt flags");
