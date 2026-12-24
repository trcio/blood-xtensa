/* The C types, registers and constants mcpwm_timer.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "driver/mcpwm_timer.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_timer_config_t), 28); AT(mcpwm_timer_config_t, clk_src, 4); AT(mcpwm_timer_config_t, resolution_hz, 8); AT(mcpwm_timer_config_t, count_mode, 12);
AT(mcpwm_timer_config_t, period_ticks, 16); AT(mcpwm_timer_config_t, intr_priority, 20); AT(mcpwm_timer_config_t, flags, 24);
IS(sizeof(mcpwm_timer_sync_phase_config_t), 12); AT(mcpwm_timer_sync_phase_config_t, count_value, 4); AT(mcpwm_timer_sync_phase_config_t, direction, 8);
IS(sizeof(mcpwm_timer_event_callbacks_t), 12); AT(mcpwm_timer_event_callbacks_t, on_empty, 4); AT(mcpwm_timer_event_callbacks_t, on_stop, 8);
IS(MCPWM_TIMER0_PRESCALE_S, 0); IS(MCPWM_TIMER0_PRESCALE_V, 0xff); IS(MCPWM_TIMER0_PERIOD_S, 8); IS(MCPWM_TIMER0_PERIOD_V, 0xffff); IS(MCPWM_TIMER0_PERIOD_UPMETHOD_S, 24); IS(MCPWM_TIMER0_PERIOD_UPMETHOD_V, 3);
IS(MCPWM_TIMER0_START_S, 0); IS(MCPWM_TIMER0_START_V, 7); IS(MCPWM_TIMER0_MOD_S, 3); IS(MCPWM_TIMER0_MOD_V, 3);
IS(MCPWM_TIMER0_PHASE_S, 4); IS(MCPWM_TIMER0_PHASE_V, 0xffff); IS(MCPWM_TIMER0_PHASE_DIRECTION_S, 20); IS(MCPWM_TIMER1_SYNCISEL_S, 3); IS(MCPWM_TIMER1_SYNCISEL_V, 7);
IS(MCPWM_TIMER_STOP_EMPTY, 0); IS(MCPWM_TIMER_STOP_FULL, 1); IS(MCPWM_TIMER_START_NO_STOP, 2); IS(MCPWM_TIMER_START_STOP_EMPTY, 3); IS(MCPWM_TIMER_START_STOP_FULL, 4);
IS(MCPWM_TIMER_CLK_SRC_DEFAULT, 6); IS(MCPWM_LL_MAX_TIMER_PRESCALE, 256);
