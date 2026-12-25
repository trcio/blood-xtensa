/* What esp_aes.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "aes/esp_aes.h"
#include "mbedtls/aes.h"
#include "../sha/clock_layout.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(esp_aes_context, key_bytes, 0); AT(esp_aes_context, key_in_hardware, 1); AT(esp_aes_context, key, 2);
IS(ESP_AES_ENCRYPT, 1); IS(ESP_AES_DECRYPT, 0); IS(MBEDTLS_ERR_AES_INVALID_KEY_LENGTH, -0x20); IS(MBEDTLS_ERR_AES_BAD_INPUT_DATA, -0x21);
IS(MBEDTLS_ERR_AES_INVALID_INPUT_LENGTH, -0x22); IS(ERR_ESP_AES_INVALID_INPUT_LENGTH, -0x22); IS(sizeof(portMUX_TYPE), 8);
#ifdef CONFIG_MBEDTLS_AES_USE_PSEUDO_ROUND_FUNC
#error "esp_aes.blood has no pseudo rounds, which the ESP32 lacks"
#endif
