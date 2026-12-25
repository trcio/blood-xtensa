/* What esp_aes_common.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "aes/esp_aes.h"
#include "mbedtls/aes.h"
#include "soc/soc_caps.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(esp_aes_context, key_bytes, 0); AT(esp_aes_context, key_in_hardware, 1); AT(esp_aes_context, key, 2); IS(sizeof(esp_aes_context), 34);
IS(MBEDTLS_ERR_AES_INVALID_KEY_LENGTH, -0x20); IS(SOC_AES_SUPPORT_AES_192, 1);
