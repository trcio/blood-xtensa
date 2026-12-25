/* What esp_sha256.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "mbedtls/sha256.h"
#include "hal/sha_types.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
typedef mbedtls_sha256_context C;
AT(C, total, 0); AT(C, state, 8); AT(C, buffer, 40); AT(C, is224, 104); AT(C, mode, 108); IS(sizeof(C), 112); IS(sizeof(((C *)0)->mode), 4);
IS(ESP_MBEDTLS_SHA256_UNUSED, 0); IS(ESP_MBEDTLS_SHA256_HARDWARE, 1); IS(ESP_MBEDTLS_SHA256_SOFTWARE, 2);
IS(SHA1, 0); IS(SHA2_256, 1); IS(SHA2_384, 2); IS(SHA2_512, 3);
