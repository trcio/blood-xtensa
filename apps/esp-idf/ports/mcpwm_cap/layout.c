/* The C types, registers and constants mcpwm_cap.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "driver/mcpwm_cap.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_cap_timer_t), 36); AT(mcpwm_cap_timer_t, group, 0); AT(mcpwm_cap_timer_t, spinlock, 4); AT(mcpwm_cap_timer_t, resolution_hz, 12); AT(mcpwm_cap_timer_t, fsm, 16);
AT(mcpwm_cap_timer_t, pm_lock, 20); AT(mcpwm_cap_timer_t, cap_channels, 24); IS(SOC_MCPWM_CAPTURE_CHANNELS_PER_TIMER, 3);
IS(sizeof(mcpwm_cap_channel_t), 32); AT(mcpwm_cap_channel_t, cap_chan_id, 0); AT(mcpwm_cap_channel_t, cap_timer, 4); AT(mcpwm_cap_channel_t, gpio_num, 12); AT(mcpwm_cap_channel_t, fsm, 16);
AT(mcpwm_cap_channel_t, intr, 20); AT(mcpwm_cap_channel_t, on_cap, 24); AT(mcpwm_cap_channel_t, user_data, 28);
IS(sizeof(mcpwm_capture_timer_config_t), 16); AT(mcpwm_capture_timer_config_t, clk_src, 4); AT(mcpwm_capture_timer_config_t, resolution_hz, 8); AT(mcpwm_capture_timer_config_t, flags, 12);
IS(sizeof(mcpwm_capture_channel_config_t), 16); AT(mcpwm_capture_channel_config_t, intr_priority, 4); AT(mcpwm_capture_channel_config_t, prescale, 8); AT(mcpwm_capture_channel_config_t, flags, 12);
IS(sizeof(mcpwm_capture_timer_sync_phase_config_t), 12); AT(mcpwm_capture_timer_sync_phase_config_t, count_value, 4); AT(mcpwm_capture_timer_sync_phase_config_t, direction, 8); IS(sizeof(mcpwm_capture_event_callbacks_t), 4);
IS(MCPWM_CAP_TIMER_EN_S, 0); IS(MCPWM_CAP_SYNCI_EN_S, 1); IS(MCPWM_CAP_SYNCI_SEL_S, 2); IS(MCPWM_CAP_SYNCI_SEL_V, 7);
IS(MCPWM_CAP0_EN_S, 0); IS(MCPWM_CAP0_MODE_S, 1); IS(MCPWM_CAP0_MODE_V, 3); IS(MCPWM_CAP0_PRESCALE_S, 3); IS(MCPWM_CAP0_PRESCALE_V, 0xff); IS(MCPWM_CAP0_IN_INVERT_S, 11); IS(MCPWM_CAP0_SW_S, 12);
IS(MCPWM_CAP0_EDGE_S, 0); IS(MCPWM_CAP2_EDGE_S, 2); IS(MCPWM_CAP_EDGE_POS, 0); IS(MCPWM_CAP_EDGE_NEG, 1);
IS(MCPWM_CAPTURE_CLK_SRC_APB, 4); IS(MCPWM_CAPTURE_CLK_SRC_DEFAULT, 4); IS(MCPWM_LL_MAX_CAPTURE_PRESCALE, 256); IS(ESP_PM_APB_FREQ_MAX, 1);
