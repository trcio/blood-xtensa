/* What esp_sha512.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "mbedtls/sha512.h"
#include "hal/sha_types.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
typedef mbedtls_sha512_context C;
AT(C, total, 0); AT(C, state, 16); AT(C, buffer, 80); AT(C, is384, 208); AT(C, mode, 212); IS(sizeof(C), 216); IS(sizeof(((C *)0)->mode), 4);
IS(ESP_MBEDTLS_SHA512_UNUSED, 0); IS(ESP_MBEDTLS_SHA512_HARDWARE, 1); IS(ESP_MBEDTLS_SHA512_SOFTWARE, 2);
IS(SHA1, 0); IS(SHA2_256, 1); IS(SHA2_384, 2); IS(SHA2_512, 3);
