/* The C types, registers and constants mcpwm_gen.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "soc/gpio_struct.h"
#include "soc/gpio_reg.h"
#include "soc/io_mux_reg.h"
#include "driver/mcpwm_gen.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_generator_config_t), 8); AT(mcpwm_generator_config_t, flags, 4);
IS(sizeof(mcpwm_gen_timer_event_action_t), 12); AT(mcpwm_gen_timer_event_action_t, direction, 0); AT(mcpwm_gen_timer_event_action_t, event, 4); AT(mcpwm_gen_timer_event_action_t, action, 8);
IS(sizeof(mcpwm_gen_compare_event_action_t), 12); AT(mcpwm_gen_compare_event_action_t, comparator, 4); AT(mcpwm_gen_compare_event_action_t, action, 8);
IS(sizeof(mcpwm_gen_brake_event_action_t), 12); AT(mcpwm_gen_brake_event_action_t, brake_mode, 4); AT(mcpwm_gen_brake_event_action_t, action, 8);
IS(sizeof(mcpwm_gen_fault_event_action_t), 12); AT(mcpwm_gen_fault_event_action_t, fault, 4); AT(mcpwm_gen_fault_event_action_t, action, 8);
IS(sizeof(mcpwm_gen_sync_event_action_t), 12); AT(mcpwm_gen_sync_event_action_t, sync, 4); AT(mcpwm_gen_sync_event_action_t, action, 8);
IS(_Alignof(mcpwm_gen_timer_event_action_t), 4);
IS(sizeof(mcpwm_dead_time_config_t), 12); AT(mcpwm_dead_time_config_t, negedge_delay_ticks, 4); AT(mcpwm_dead_time_config_t, flags, 8);
IS(MCPWM_GEN0_A_UTEZ_S, 0); IS(MCPWM_GEN0_A_UTEP_S, 2); IS(MCPWM_GEN0_A_UTEA_S, 4); IS(MCPWM_GEN0_A_UTEB_S, 6); IS(MCPWM_GEN0_A_UT0_S, 8); IS(MCPWM_GEN0_A_UT1_S, 10);
IS(MCPWM_GEN0_A_DTEZ_S, 12); IS(MCPWM_GEN0_A_DTEP_S, 14); IS(MCPWM_GEN0_A_DTEA_S, 16); IS(MCPWM_GEN0_A_DTEB_S, 18); IS(MCPWM_GEN0_A_DT0_S, 20); IS(MCPWM_GEN0_A_DT1_S, 22);
IS(MCPWM_GEN0_T0_SEL_S, 4); IS(MCPWM_GEN0_T1_SEL_S, 7); IS(MCPWM_GEN0_T0_SEL_V, 7);
IS(MCPWM_GEN0_CNTUFORCE_UPMETHOD_S, 0); IS(MCPWM_GEN0_CNTUFORCE_UPMETHOD_V, 0x3f); IS(MCPWM_GEN0_A_CNTUFORCE_MODE_S, 6); IS(MCPWM_GEN0_B_CNTUFORCE_MODE_S, 8);
IS(MCPWM_GEN0_A_NCIFORCE_S, 10); IS(MCPWM_GEN0_A_NCIFORCE_MODE_S, 11); IS(MCPWM_GEN0_B_NCIFORCE_S, 13); IS(MCPWM_GEN0_B_NCIFORCE_MODE_S, 14);
IS(MCPWM_DT0_DEB_MODE_S, 8); IS(MCPWM_DT0_A_OUTSWAP_S, 9); IS(MCPWM_DT0_B_OUTSWAP_S, 10); IS(MCPWM_DT0_RED_INSEL_S, 11); IS(MCPWM_DT0_FED_INSEL_S, 12);
IS(MCPWM_DT0_RED_OUTINVERT_S, 13); IS(MCPWM_DT0_FED_OUTINVERT_S, 14); IS(MCPWM_DT0_A_OUTBYPASS_S, 15); IS(MCPWM_DT0_B_OUTBYPASS_S, 16); IS(MCPWM_DT0_FED_V, 0xffff); IS(MCPWM_DT0_RED_V, 0xffff);
IS(MCPWM_FH0_A_CBC_D_S, 8); IS(MCPWM_FH0_A_CBC_U_S, 10); IS(MCPWM_FH0_A_OST_D_S, 12); IS(MCPWM_FH0_A_OST_U_S, 14); IS(MCPWM_FH0_B_CBC_D_S, 16); IS(MCPWM_FH0_B_OST_U_S, 22);
IS(MCPWM_TIMER_EVENT_EMPTY, 0); IS(MCPWM_TIMER_EVENT_FULL, 1); IS(MCPWM_TIMER_EVENT_INVALID, 2); IS(MCPWM_OPER_BRAKE_MODE_INVALID, 2); IS(MCPWM_GEN_ACTION_TOGGLE, 3);
IS(MCPWM_TRIGGER_NO_ASSIGN, 0); IS(MCPWM_TRIGGER_GPIO_FAULT, 1); IS(MCPWM_TRIGGER_SYNC_EVENT, 2); IS(MCPWM_LL_MAX_DEAD_DELAY, 65536);
IS(DR_REG_IO_MUX_BASE, 0x3ff49000); IS(FUN_IE, 1 << 9); IS(DR_REG_GPIO_BASE + offsetof(gpio_dev_t, pin), 0x3ff44088); IS(GPIO_PIN0_PAD_DRIVER_S, 2);
