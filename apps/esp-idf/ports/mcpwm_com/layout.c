/* The C types, registers and constants mcpwm.blood and mcpwm_com.blood spell out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_periph.h"
#include "soc/mcpwm_reg.h"
#include "soc/gpio_struct.h"
#include "soc/gpio_pins.h"
#include "soc/io_mux_reg.h"
#include "esp_clk_tree.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
#ifdef CONFIG_PM_ENABLE
#define NAME 16
AT(mcpwm_group_t, pm_lock_name, 88);
#else
#define NAME 0
#endif
IS(sizeof(mcpwm_group_t), 88 + NAME); IS(sizeof(mcpwm_hal_context_t), 4); IS(sizeof(portMUX_TYPE), 8); IS(sizeof(_lock_t), 4);
AT(mcpwm_group_t, group_id, 0); AT(mcpwm_group_t, intr_priority, 4); AT(mcpwm_group_t, hal, 8); AT(mcpwm_group_t, spinlock, 12);
AT(mcpwm_group_t, prescale, 20); AT(mcpwm_group_t, resolution_hz, 24); AT(mcpwm_group_t, pm_lock, 28); AT(mcpwm_group_t, clk_src, 32);
AT(mcpwm_group_t, cap_timer, 36); AT(mcpwm_group_t, timers, 40); AT(mcpwm_group_t, operators, 52); AT(mcpwm_group_t, gpio_faults, 64); AT(mcpwm_group_t, gpio_sync_srcs, 76);
IS(sizeof(mcpwm_timer_t), 56); AT(mcpwm_timer_t, timer_id, 0); AT(mcpwm_timer_t, group, 4); AT(mcpwm_timer_t, fsm, 8); AT(mcpwm_timer_t, spinlock, 12);
AT(mcpwm_timer_t, intr, 20); AT(mcpwm_timer_t, resolution_hz, 24); AT(mcpwm_timer_t, peak_ticks, 28); AT(mcpwm_timer_t, sync_src, 32); AT(mcpwm_timer_t, count_mode, 36);
AT(mcpwm_timer_t, on_full, 40); AT(mcpwm_timer_t, on_empty, 44); AT(mcpwm_timer_t, on_stop, 48); AT(mcpwm_timer_t, user_data, 52);
IS(sizeof(mcpwm_oper_t), 92); AT(mcpwm_oper_t, oper_id, 0); AT(mcpwm_oper_t, group, 4); AT(mcpwm_oper_t, timer, 8); AT(mcpwm_oper_t, spinlock, 12);
AT(mcpwm_oper_t, intr, 20); AT(mcpwm_oper_t, generators, 24); AT(mcpwm_oper_t, comparators, 32); AT(mcpwm_oper_t, triggers, 40); AT(mcpwm_oper_t, soft_fault, 48);
AT(mcpwm_oper_t, brake_mode_on_soft_fault, 52); AT(mcpwm_oper_t, brake_mode_on_gpio_fault, 56); AT(mcpwm_oper_t, deadtime_resolution_hz, 68);
AT(mcpwm_oper_t, posedge_delay_owner, 72); AT(mcpwm_oper_t, negedge_delay_owner, 76); AT(mcpwm_oper_t, on_brake_cbc, 80); AT(mcpwm_oper_t, on_brake_ost, 84); AT(mcpwm_oper_t, user_data, 88);
IS(sizeof(mcpwm_oper_cmpr_t), 36); AT(mcpwm_oper_cmpr_t, base.cmpr_id, 0); AT(mcpwm_oper_cmpr_t, base.oper, 4); AT(mcpwm_oper_cmpr_t, base.spinlock, 8);
AT(mcpwm_oper_cmpr_t, base.compare_ticks, 16); AT(mcpwm_oper_cmpr_t, base.type, 20); AT(mcpwm_oper_cmpr_t, intr, 24); AT(mcpwm_oper_cmpr_t, on_reach, 28); AT(mcpwm_oper_cmpr_t, user_data, 32);
IS(sizeof(mcpwm_gen_t), 20); AT(mcpwm_gen_t, gen_id, 0); AT(mcpwm_gen_t, oper, 4); AT(mcpwm_gen_t, gen_gpio_num, 8); AT(mcpwm_gen_t, spinlock, 12);
AT(mcpwm_fault_t, group, 0); AT(mcpwm_fault_t, type, 4); AT(mcpwm_fault_t, del, 8); AT(mcpwm_sync_t, group, 0); AT(mcpwm_sync_t, type, 4); AT(mcpwm_sync_t, del, 8);
IS(sizeof(mcpwm_gpio_fault_t), 36); AT(mcpwm_gpio_fault_t, base, 0); AT(mcpwm_gpio_fault_t, fault_id, 12); AT(mcpwm_gpio_fault_t, gpio_num, 16); AT(mcpwm_gpio_fault_t, intr, 20);
AT(mcpwm_gpio_fault_t, on_fault_enter, 24); AT(mcpwm_gpio_fault_t, on_fault_exit, 28); AT(mcpwm_gpio_fault_t, user_data, 32);
IS(sizeof(mcpwm_soft_fault_t), 16); AT(mcpwm_soft_fault_t, base, 0); AT(mcpwm_soft_fault_t, oper, 12);
IS(sizeof(mcpwm_gpio_sync_src_t), 20); AT(mcpwm_gpio_sync_src_t, base, 0); AT(mcpwm_gpio_sync_src_t, sync_id, 12); AT(mcpwm_gpio_sync_src_t, gpio_num, 16);
IS(sizeof(mcpwm_timer_sync_src_t), 16); AT(mcpwm_timer_sync_src_t, timer, 12);
IS(sizeof(mcpwm_soft_sync_src_t), 20); AT(mcpwm_soft_sync_src_t, soft_sync_from, 12); AT(mcpwm_soft_sync_src_t, timer, 16); AT(mcpwm_soft_sync_src_t, cap_timer, 16);
IS(sizeof(mcpwm_timer_event_data_t), 8); AT(mcpwm_timer_event_data_t, direction, 4); IS(sizeof(mcpwm_compare_event_data_t), 8); AT(mcpwm_compare_event_data_t, direction, 4);
IS(sizeof(mcpwm_capture_event_data_t), 8); AT(mcpwm_capture_event_data_t, cap_edge, 4); IS(sizeof(mcpwm_brake_event_data_t), 0); IS(sizeof(mcpwm_fault_event_data_t), 0);

IS(SOC_MCPWM_GROUPS, 2); IS(SOC_MCPWM_TIMERS_PER_GROUP, 3); IS(SOC_MCPWM_OPERATORS_PER_GROUP, 3); IS(SOC_MCPWM_GPIO_FAULTS_PER_GROUP, 3); IS(SOC_MCPWM_GPIO_SYNCHROS_PER_GROUP, 3);
IS(SOC_MCPWM_COMPARATORS_PER_OPERATOR, 2); IS(SOC_MCPWM_GENERATORS_PER_OPERATOR, 2); IS(SOC_MCPWM_TRIGGERS_PER_OPERATOR, 2);
IS(MCPWM_FAULT_TYPE_GPIO, 0); IS(MCPWM_FAULT_TYPE_SOFT, 1); IS(MCPWM_SYNC_TYPE_TIMER, 0); IS(MCPWM_SYNC_TYPE_GPIO, 1); IS(MCPWM_SYNC_TYPE_SOFT, 2);
IS(MCPWM_SOFT_SYNC_FROM_NONE, 0); IS(MCPWM_SOFT_SYNC_FROM_TIMER, 1); IS(MCPWM_SOFT_SYNC_FROM_CAP, 2);
IS(MCPWM_TIMER_FSM_INIT, 0); IS(MCPWM_TIMER_FSM_ENABLE, 1); IS(MCPWM_CAP_TIMER_FSM_INIT, 0); IS(MCPWM_CAP_TIMER_FSM_ENABLE, 1); IS(MCPWM_CAP_CHAN_FSM_INIT, 0); IS(MCPWM_CAP_CHAN_FSM_ENABLE, 1);
IS(MCPWM_TIMER_DIRECTION_UP, 0); IS(MCPWM_TIMER_DIRECTION_DOWN, 1); IS(MCPWM_OPER_BRAKE_MODE_CBC, 0); IS(MCPWM_OPER_BRAKE_MODE_OST, 1);
IS(MCPWM_TIMER_COUNT_MODE_PAUSE, 0); IS(MCPWM_TIMER_COUNT_MODE_UP, 1); IS(MCPWM_TIMER_COUNT_MODE_DOWN, 2); IS(MCPWM_TIMER_COUNT_MODE_UP_DOWN, 3);

AT(mcpwm_dev_t, clk_cfg, 0x00); AT(mcpwm_dev_t, timer, 0x04); AT(mcpwm_dev_t, timer[1], 0x14); AT(mcpwm_dev_t, timer_synci_cfg, 0x34); AT(mcpwm_dev_t, operator_timersel, 0x38);
AT(mcpwm_dev_t, operators, 0x3c); AT(mcpwm_dev_t, operators[1], 0x74); AT(mcpwm_dev_t, fault_detect, 0xe4); AT(mcpwm_dev_t, cap_timer_cfg, 0xe8); AT(mcpwm_dev_t, cap_timer_phase, 0xec);
AT(mcpwm_dev_t, cap_chn_cfg, 0xf0); AT(mcpwm_dev_t, cap_chn, 0xfc); AT(mcpwm_dev_t, cap_status, 0x108); AT(mcpwm_dev_t, int_ena, 0x110); AT(mcpwm_dev_t, int_st, 0x118); AT(mcpwm_dev_t, int_clr, 0x11c);
AT(mcpwm_timer_regs_t, timer_cfg0, 0); AT(mcpwm_timer_regs_t, timer_cfg1, 4); AT(mcpwm_timer_regs_t, timer_sync, 8); AT(mcpwm_timer_regs_t, timer_status, 12);
AT(mcpwm_operator_reg_t, gen_stmp_cfg, 0x00); AT(mcpwm_operator_reg_t, timestamp, 0x04); AT(mcpwm_operator_reg_t, gen_cfg0, 0x0c); AT(mcpwm_operator_reg_t, gen_force, 0x10);
AT(mcpwm_operator_reg_t, generator, 0x14); AT(mcpwm_operator_reg_t, dt_cfg, 0x1c); AT(mcpwm_operator_reg_t, dt_fed_cfg, 0x20); AT(mcpwm_operator_reg_t, dt_red_cfg, 0x24);
AT(mcpwm_operator_reg_t, carrier_cfg, 0x28); AT(mcpwm_operator_reg_t, fh_cfg0, 0x2c); AT(mcpwm_operator_reg_t, fh_cfg1, 0x30); AT(mcpwm_operator_reg_t, fh_status, 0x34);
/* Bitfield positions have no offsetof, but the register header names the same bits. */
IS(MCPWM_CLK_PRESCALE_S, 0); IS(MCPWM_CLK_PRESCALE_V, 0xff); IS(MCPWM_LL_MAX_GROUP_PRESCALE, 256); IS(MCPWM_LL_MAX_COUNT_VALUE, 65536);
IS(MCPWM_TIMER0_VALUE_S, 0); IS(MCPWM_TIMER0_VALUE_V, 0xffff); IS(MCPWM_TIMER0_DIRECTION_S, 16);
IS(MCPWM_TIMER0_SYNCI_EN_S, 0); IS(MCPWM_TIMER0_SYNC_SW_S, 1); IS(MCPWM_TIMER0_SYNCO_SEL_S, 2); IS(MCPWM_TIMER0_SYNCO_SEL_V, 3);
IS(MCPWM_LL_EVENT_TIMER_STOP(0), 1 << 0); IS(MCPWM_LL_EVENT_TIMER_EMPTY(0), 1 << 3); IS(MCPWM_LL_EVENT_TIMER_FULL(0), 1 << 6); IS(MCPWM_LL_EVENT_FAULT_ENTER(0), 1 << 9);
IS(MCPWM_LL_EVENT_FAULT_EXIT(0), 1 << 12); IS(MCPWM_LL_EVENT_CMP_EQUAL(0, 0), 1 << 15); IS(MCPWM_LL_EVENT_CMP_EQUAL(0, 1), 1 << 18); IS(MCPWM_LL_EVENT_OPER_BRAKE_CBC(0), 1 << 21);
IS(MCPWM_LL_EVENT_OPER_BRAKE_OST(0), 1 << 24); IS(MCPWM_LL_EVENT_CAPTURE(0), 1 << 27);
IS(DPORT_PERIP_CLK_EN_REG, 0x3ff000c0); IS(DPORT_PERIP_RST_EN_REG, 0x3ff000c4); IS(DPORT_PWM0_CLK_EN, 1 << 17); IS(DPORT_PWM1_CLK_EN, 1 << 20); IS(DPORT_PWM0_RST, 1 << 17); IS(DPORT_PWM1_RST, 1 << 20);

IS(sizeof(mcpwm_periph_signals.groups[0]), 68); AT(mcpwm_signal_conn_t, groups[0].irq_id, 4); AT(mcpwm_signal_conn_t, groups[0].operators, 8); AT(mcpwm_signal_conn_t, groups[0].operators[1], 16);
AT(mcpwm_signal_conn_t, groups[0].gpio_faults, 32); AT(mcpwm_signal_conn_t, groups[0].captures, 44); AT(mcpwm_signal_conn_t, groups[0].gpio_synchros, 56);
IS(GPIO_MATRIX_CONST_ZERO_INPUT, 0x30); IS(PIN_FUNC_GPIO, 2); IS(DR_REG_GPIO_BASE + offsetof(gpio_dev_t, enable_w1ts), 0x3ff44024); IS(DR_REG_GPIO_BASE + offsetof(gpio_dev_t, enable1_w1ts), 0x3ff44030);
IS(ESP_INTR_FLAG_SHARED, 1 << 8); IS(ESP_INTR_FLAG_IRAM, 1 << 10); IS(ESP_INTR_FLAG_INTRDISABLED, 1 << 11); IS(MCPWM_ALLOW_INTR_PRIORITY_MASK, 14); IS(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, 1 << 11 | 1 << 2);
IS(ESP_PM_APB_FREQ_MAX, 1); IS(MCPWM_GROUP_CLOCK_DEFAULT_PRESCALE, 2); IS(ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED, 0); IS(sizeof(mcpwm_hal_init_config_t), 4);
#if SOC_MCPWM_SUPPORT_EVENT_COMPARATOR || SOC_MCPWM_SUPPORT_SLEEP_RETENTION || SOC_MCPWM_CAPTURE_CLK_FROM_GROUP
#error "the MCPWM ports leave out what the ESP32 lacks"
#endif
