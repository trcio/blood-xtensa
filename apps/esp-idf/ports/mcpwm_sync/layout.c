/* The C types, registers and constants mcpwm_sync.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "driver/mcpwm_sync.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_timer_sync_src_config_t), 8); AT(mcpwm_timer_sync_src_config_t, flags, 4);
IS(sizeof(mcpwm_gpio_sync_src_config_t), 12); AT(mcpwm_gpio_sync_src_config_t, gpio_num, 4); AT(mcpwm_gpio_sync_src_config_t, flags, 8);
IS(MCPWM_TIMER_EVENT_EMPTY, 0); IS(MCPWM_TIMER_EVENT_FULL, 1); IS(MCPWM_EXTERNAL_SYNCI0_INVERT_S, 9); IS(MCPWM_EXTERNAL_SYNCI2_INVERT_S, 11); IS(MCPWM_CAP_SYNC_SW_S, 5);
