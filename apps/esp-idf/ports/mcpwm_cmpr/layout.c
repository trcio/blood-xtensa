/* The C types, registers and constants mcpwm_cmpr.blood spells out, checked by the compiler that builds IDF. The shared
   module's are in mcpwm_com/layout.c's hands. */
#include <stddef.h>
#include "src/mcpwm_private.h"
#include "hal/mcpwm_ll.h"
#include "soc/mcpwm_reg.h"
#include "driver/mcpwm_cmpr.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(mcpwm_comparator_config_t), 8); AT(mcpwm_comparator_config_t, flags, 4); IS(sizeof(mcpwm_comparator_event_callbacks_t), 4);
IS(MCPWM_GEN0_A_UPMETHOD_S, 0); IS(MCPWM_GEN0_B_UPMETHOD_S, 4); IS(MCPWM_GEN0_A_UPMETHOD_V, 15); IS(MCPWM_GEN0_A_S, 0); IS(MCPWM_GEN0_A_V, 0xffff);
IS(MCPWM_OPERATOR_COMPARATOR, 0);
