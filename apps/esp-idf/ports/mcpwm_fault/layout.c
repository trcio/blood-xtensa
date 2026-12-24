/* The C types, registers and constants mcpwm_fault.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "driver/mcpwm_fault.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_gpio_fault_config_t), 16); AT(mcpwm_gpio_fault_config_t, intr_priority, 4); AT(mcpwm_gpio_fault_config_t, gpio_num, 8); AT(mcpwm_gpio_fault_config_t, flags, 12);
IS(sizeof(mcpwm_fault_event_callbacks_t), 8); AT(mcpwm_fault_event_callbacks_t, on_fault_exit, 4);
IS(MCPWM_F0_EN_S, 0); IS(MCPWM_F2_EN_S, 2); IS(MCPWM_F0_POLE_S, 3); IS(MCPWM_F2_POLE_S, 5); IS(MCPWM_FH0_FORCE_CBC_S, 3); IS(MCPWM_FH0_FORCE_OST_S, 4);
