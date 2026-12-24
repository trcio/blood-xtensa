/* The C types system_time.blood spells out, checked by the compiler that builds IDF. */
#include "esp_timer.h"
#include "esp_timer_impl.h"
#include "esp_system.h"
#include "esp_newlib.h"
#include "esp_private/startup_internal.h"
#include "esp_private/system_internal.h"
#include "esp32/rtc.h"

#define RETURNS(call, type) _Static_assert(__builtin_types_compatible_p(__typeof__(call), type), #call)
RETURNS(esp_rtc_get_time_us(), uint64_t); RETURNS(esp_timer_impl_get_time(), int64_t); RETURNS(esp_timer_get_time(), int64_t);
RETURNS(esp_system_get_time(), int64_t); RETURNS(esp_system_get_time_resolution(), uint32_t);
_Static_assert(__builtin_types_compatible_p(__typeof__(g_startup_time), uint64_t), "g_startup_time");
_Static_assert(__builtin_types_compatible_p(shutdown_handler_t, void (*)(void)), "shutdown_handler_t");
