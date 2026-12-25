/* What esp_timing.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include <sys/time.h>
#include "mbedtls/timing.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(mbedtls_timing_delay_context, MBEDTLS_PRIVATE(timer), 0); AT(mbedtls_timing_delay_context, MBEDTLS_PRIVATE(int_ms), 32);
AT(mbedtls_timing_delay_context, MBEDTLS_PRIVATE(fin_ms), 36); AT(struct timeval, tv_usec, 8); IS(sizeof(struct timeval), 16);
