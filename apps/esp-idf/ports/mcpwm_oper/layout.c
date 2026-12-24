/* The C types, registers and constants mcpwm_oper.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "driver/mcpwm_oper.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_operator_config_t), 12); AT(mcpwm_operator_config_t, intr_priority, 4); AT(mcpwm_operator_config_t, flags, 8);
IS(sizeof(mcpwm_carrier_config_t), 20); AT(mcpwm_carrier_config_t, frequency_hz, 4); AT(mcpwm_carrier_config_t, first_pulse_duration_us, 8); AT(mcpwm_carrier_config_t, duty_cycle, 12); AT(mcpwm_carrier_config_t, flags, 16);
IS(sizeof(mcpwm_brake_config_t), 12); AT(mcpwm_brake_config_t, brake_mode, 4); AT(mcpwm_brake_config_t, flags, 8);
IS(sizeof(mcpwm_operator_event_callbacks_t), 8); AT(mcpwm_operator_event_callbacks_t, on_brake_ost, 4);
IS(MCPWM_GEN0_CFG_UPMETHOD_S, 0); IS(MCPWM_GEN0_CFG_UPMETHOD_V, 15); IS(MCPWM_DT0_FED_UPMETHOD_S, 0); IS(MCPWM_DT0_RED_UPMETHOD_S, 4); IS(MCPWM_DT0_CLK_SEL_S, 17);
IS(MCPWM_CARRIER0_EN_S, 0); IS(MCPWM_CARRIER0_PRESCALE_S, 1); IS(MCPWM_CARRIER0_PRESCALE_V, 15); IS(MCPWM_CARRIER0_DUTY_S, 5); IS(MCPWM_CARRIER0_DUTY_V, 7);
IS(MCPWM_CARRIER0_OSHTWTH_S, 8); IS(MCPWM_CARRIER0_OSHTWTH_V, 15); IS(MCPWM_CARRIER0_OUT_INVERT_S, 12); IS(MCPWM_CARRIER0_IN_INVERT_S, 13);
IS(MCPWM_FH0_SW_CBC_S, 0); IS(MCPWM_FH0_F0_CBC_S, 3); IS(MCPWM_FH0_F2_CBC_S, 1); IS(MCPWM_FH0_SW_OST_S, 4); IS(MCPWM_FH0_F0_OST_S, 7); IS(MCPWM_FH0_F2_OST_S, 5);
IS(MCPWM_FH0_CLR_OST_S, 0); IS(MCPWM_FH0_CBCPULSE_S, 1); IS(MCPWM_FH0_CBCPULSE_V, 3); IS(MCPWM_FH0_CBC_ON_S, 0); IS(MCPWM_FH0_OST_ON_S, 1); IS(MCPWM_OPERATOR1_TIMERSEL_S, 2);
IS(MCPWM_CARRIER_CLK_SRC_DEFAULT, 6); IS(MCPWM_LL_MAX_CARRIER_PRESCALE, 16); IS(MCPWM_LL_MAX_CARRIER_ONESHOT, 16);
